/*
Open Asset Import Library (assimp)
----------------------------------------------------------------------

Copyright (c) 2006-2025, assimp team

All rights reserved.

Redistribution and use of this software in source and binary forms,
with or without modification, are permitted provided that the
following conditions are met:

* Redistributions of source code must retain the above
  copyright notice, this list of conditions and the
  following disclaimer.

* Redistributions in binary form must reproduce the above
  copyright notice, this list of conditions and the
  following disclaimer in the documentation and/or other
  materials provided with the distribution.

* Neither the name of the assimp team, nor the names of its
  contributors may be used to endorse or promote products
  derived from this software without specific prior
  written permission of the assimp team.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

----------------------------------------------------------------------
*/

#include "SceneColorSpace.h"

#include <assimp/material.h>
#include <assimp/mesh.h>
#include <assimp/scene.h>

#include <cstring>

namespace Assimp {

namespace {

constexpr char kColorKeyPrefix[] = "$clr.";
constexpr size_t kColorKeyPrefixLength = sizeof(kColorKeyPrefix) - 1;
// glTF's KHR_materials_volume attenuation colour is the one colour stored outside `$clr.`.
constexpr char kVolumeAttenuationColorKey[] = "$mat.volume.attenuationColor";

enum class Direction { ToLinear, ToSrgb };

bool Resolve(ColorEncoding from, ColorEncoding to, Direction &direction) {
    if (from == ColorEncoding::SRGB && to != ColorEncoding::SRGB) {
        direction = Direction::ToLinear;
        return true;
    }
    if (to == ColorEncoding::SRGB && from != ColorEncoding::SRGB) {
        direction = Direction::ToSrgb;
        return true;
    }
    return false;
}

inline float Apply(Direction direction, float c) {
    return direction == Direction::ToLinear ? SrgbToLinear(c) : LinearToSrgb(c);
}

template <typename T>
void ConvertRgb(Direction direction, T *rgb) {
    for (int i = 0; i < 3; ++i) {
        rgb[i] = static_cast<T>(Apply(direction, static_cast<float>(rgb[i])));
    }
}

// Converts a colour property's payload in place. Alpha, the fourth component, is left alone.
void ConvertPropertyData(Direction direction, aiPropertyTypeInfo type, char *data) {
    if (type == aiPTI_Double) {
        double rgb[3];
        std::memcpy(rgb, data, sizeof rgb);
        ConvertRgb(direction, rgb);
        std::memcpy(data, rgb, sizeof rgb);
    } else {
        float rgb[3];
        std::memcpy(rgb, data, sizeof rgb);
        ConvertRgb(direction, rgb);
        std::memcpy(data, rgb, sizeof rgb);
    }
}

void ConvertColorArray(Direction direction, aiColor4D *colors, unsigned int count) {
    for (unsigned int i = 0; i < count; ++i) {
        colors[i].r = static_cast<float>(Apply(direction, static_cast<float>(colors[i].r)));
        colors[i].g = static_cast<float>(Apply(direction, static_cast<float>(colors[i].g)));
        colors[i].b = static_cast<float>(Apply(direction, static_cast<float>(colors[i].b)));
    }
}

// Visits every vertex-colour array of the scene: each mesh's colour sets and those of its morph targets.
template <typename Visit>
void ForEachColorArray(const aiScene *scene, Visit &&visit) {
    for (unsigned int m = 0; m < scene->mNumMeshes; ++m) {
        aiMesh *mesh = scene->mMeshes[m];
        if (mesh == nullptr) {
            continue;
        }
        for (unsigned int set = 0; set < AI_MAX_NUMBER_OF_COLOR_SETS; ++set) {
            if (mesh->mColors[set] != nullptr) {
                visit(&mesh->mColors[set], mesh->mNumVertices);
            }
        }
        for (unsigned int a = 0; a < mesh->mNumAnimMeshes; ++a) {
            aiAnimMesh *anim = mesh->mAnimMeshes ? mesh->mAnimMeshes[a] : nullptr;
            if (anim == nullptr) {
                continue;
            }
            for (unsigned int set = 0; set < AI_MAX_NUMBER_OF_COLOR_SETS; ++set) {
                if (anim->mColors[set] != nullptr) {
                    visit(&anim->mColors[set], anim->mNumVertices);
                }
            }
        }
    }
}

// Visits every colour property of every material in the scene.
template <typename Visit>
void ForEachColorProperty(const aiScene *scene, Visit &&visit) {
    for (unsigned int m = 0; m < scene->mNumMaterials; ++m) {
        aiMaterial *material = scene->mMaterials[m];
        if (material == nullptr) {
            continue;
        }
        for (unsigned int p = 0; p < material->mNumProperties; ++p) {
            aiMaterialProperty *prop = material->mProperties[p];
            if (prop != nullptr && IsColorProperty(*prop)) {
                visit(prop);
            }
        }
    }
}

} // namespace

bool IsColorProperty(const aiMaterialProperty &prop) {
    const char *key = prop.mKey.C_Str();
    const bool colorKey = std::strncmp(key, kColorKeyPrefix, kColorKeyPrefixLength) == 0 ||
                          std::strcmp(key, kVolumeAttenuationColorKey) == 0;
    if (!colorKey || prop.mData == nullptr) {
        return false;
    }
    size_t componentSize = 0;
    if (prop.mType == aiPTI_Float) {
        componentSize = sizeof(float);
    } else if (prop.mType == aiPTI_Double) {
        componentSize = sizeof(double);
    } else {
        return false;
    }
    const size_t components = prop.mDataLength / componentSize;
    return prop.mDataLength % componentSize == 0 && (components == 3 || components == 4);
}

void ConvertSceneColors(aiScene *scene, ColorEncoding from, ColorEncoding to) {
    Direction direction;
    if (scene == nullptr || !Resolve(from, to, direction)) {
        return;
    }
    ForEachColorProperty(scene, [direction](aiMaterialProperty *prop) {
        ConvertPropertyData(direction, prop->mType, prop->mData);
    });
    ForEachColorArray(scene, [direction](aiColor4D **slot, unsigned int count) {
        ConvertColorArray(direction, *slot, count);
    });
}

ScopedSceneColorEncoding::ScopedSceneColorEncoding(const aiScene *scene, ColorEncoding target) {
    Direction direction;
    if (scene == nullptr || !Resolve(ColorEncoding::Linear, target, direction)) {
        return;
    }
    ForEachColorProperty(scene, [this, direction](aiMaterialProperty *prop) {
        std::unique_ptr<char[]> converted(new char[prop->mDataLength]);
        std::memcpy(converted.get(), prop->mData, prop->mDataLength);
        ConvertPropertyData(direction, prop->mType, converted.get());
        mProperties.push_back(PropertySwap{ prop, prop->mData, std::move(converted) });
        prop->mData = mProperties.back().converted.get();
    });
    ForEachColorArray(scene, [this, direction](aiColor4D **slot, unsigned int count) {
        std::unique_ptr<aiColor4D[]> converted(new aiColor4D[count]);
        std::memcpy(converted.get(), *slot, sizeof(aiColor4D) * count);
        ConvertColorArray(direction, converted.get(), count);
        mColorArrays.push_back(ColorArraySwap{ slot, *slot, std::move(converted) });
        *slot = mColorArrays.back().converted.get();
    });
}

ScopedSceneColorEncoding::~ScopedSceneColorEncoding() {
    for (PropertySwap &swap : mProperties) {
        swap.prop->mData = swap.original;
    }
    for (ColorArraySwap &swap : mColorArrays) {
        *swap.slot = swap.original;
    }
}

} // namespace Assimp
