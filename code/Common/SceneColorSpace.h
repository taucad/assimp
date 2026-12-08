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

/** @file SceneColorSpace.h
 *  @brief Converts an aiScene's colours between the linear working space and a file encoding.
 *  See <assimp/ColorSpace.h> for the contract. These are the only functions that move scene
 *  colours between encodings; importers and exporters do not call them.
 */
#pragma once
#ifndef AI_SCENECOLORSPACE_H_INC
#define AI_SCENECOLORSPACE_H_INC

#include <assimp/ColorSpace.h>
#include <assimp/color4.h>
#include <assimp/defs.h>

#include <memory>
#include <vector>

struct aiScene;
struct aiMaterialProperty;

namespace Assimp {

/** Whether a material property holds a colour under the scene's colour-space contract:
 *  a float or double property of 3 or 4 components whose key starts with `$clr.`, or
 *  `$mat.volume.attenuationColor`. */
ASSIMP_API bool IsColorProperty(const aiMaterialProperty &prop);

/** Converts every colour in the scene, in place, from one encoding to another.
 *  A no-op unless exactly one side is ColorEncoding::SRGB. */
ASSIMP_API void ConvertSceneColors(aiScene *scene, ColorEncoding from, ColorEncoding to);

/** Presents a scene's colours in a file encoding for as long as the guard lives, without copying
 *  meshes: colour property buffers and vertex-colour arrays are swapped for converted copies and
 *  the originals restored on destruction, also when an exception unwinds. The scene's other data is
 *  untouched. Used by the exporter on its no-copy path; not safe while another thread reads the scene. */
class ASSIMP_API ScopedSceneColorEncoding {
public:
    ScopedSceneColorEncoding(const aiScene *scene, ColorEncoding target);
    ~ScopedSceneColorEncoding();

    ScopedSceneColorEncoding(const ScopedSceneColorEncoding &) = delete;
    ScopedSceneColorEncoding &operator=(const ScopedSceneColorEncoding &) = delete;

private:
    struct PropertySwap {
        aiMaterialProperty *prop;
        char *original;
        std::unique_ptr<char[]> converted;
    };
    struct ColorArraySwap {
        aiColor4D **slot;
        aiColor4D *original;
        std::unique_ptr<aiColor4D[]> converted;
    };
    std::vector<PropertySwap> mProperties;
    std::vector<ColorArraySwap> mColorArrays;
};

} // namespace Assimp

#endif // AI_SCENECOLORSPACE_H_INC
