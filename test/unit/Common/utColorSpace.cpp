/*
---------------------------------------------------------------------------
Open Asset Import Library (assimp)
---------------------------------------------------------------------------

Copyright (c) 2006-2025, assimp team

All rights reserved.

Redistribution and use of this software in source and binary forms,
with or without modification, are permitted provided that the following
conditions are met:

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
---------------------------------------------------------------------------
*/
#include "UnitTestPCH.h"

#include "Common/SceneColorSpace.h"

#include <assimp/ColorSpace.h>
#include <assimp/Exporter.hpp>
#include <assimp/BaseImporter.h>
#include <assimp/Importer.hpp>
#include <assimp/material.h>
#include <assimp/scene.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <sstream>
#include <string>

using namespace Assimp;

namespace {

// Tau green #00987C and mid grey #808080, as linear values.
constexpr float kGreenLinearG = 0.3139887f;
constexpr float kGreenLinearB = 0.2015563f;
constexpr float kGreyLinear = 0.2158605f;

aiScene *MakeTriangleScene(const aiColor4D &diffuse, bool withVertexColors) {
    auto *scene = new aiScene;
    scene->mNumMaterials = 1;
    scene->mMaterials = new aiMaterial *[1];
    scene->mMaterials[0] = new aiMaterial;
    aiString name("Green");
    scene->mMaterials[0]->AddProperty(&name, AI_MATKEY_NAME);
    scene->mMaterials[0]->AddProperty(&diffuse, 1, AI_MATKEY_COLOR_DIFFUSE);
    scene->mMaterials[0]->AddProperty(&diffuse, 1, AI_MATKEY_BASE_COLOR);
    const float shininess = 0.5f;
    scene->mMaterials[0]->AddProperty(&shininess, 1, AI_MATKEY_SHININESS);

    scene->mNumMeshes = 1;
    scene->mMeshes = new aiMesh *[1];
    aiMesh *mesh = scene->mMeshes[0] = new aiMesh;
    mesh->mMaterialIndex = 0;
    mesh->mPrimitiveTypes = aiPrimitiveType_TRIANGLE;
    mesh->mNumVertices = 3;
    mesh->mVertices = new aiVector3D[3]{ aiVector3D(0, 0, 0), aiVector3D(1, 0, 0), aiVector3D(0, 1, 0) };
    if (withVertexColors) {
        mesh->mColors[0] = new aiColor4D[3]{ diffuse, diffuse, diffuse };
    }
    mesh->mNumFaces = 1;
    mesh->mFaces = new aiFace[1];
    mesh->mFaces[0].mNumIndices = 3;
    mesh->mFaces[0].mIndices = new unsigned int[3]{ 0, 1, 2 };

    scene->mRootNode = new aiNode;
    scene->mRootNode->mNumMeshes = 1;
    scene->mRootNode->mMeshes = new unsigned int[1]{ 0 };
    return scene;
}

aiColor4D Diffuse(const aiScene *scene) {
    aiColor4D color;
    EXPECT_EQ(aiReturn_SUCCESS, scene->mMaterials[0]->Get(AI_MATKEY_COLOR_DIFFUSE, color));
    return color;
}

} // namespace

TEST(ColorSpaceTest, transferFunctionsMatchIec61966) {
    EXPECT_NEAR(SrgbToLinear(152.0f / 255.0f), kGreenLinearG, 1e-6f);
    EXPECT_NEAR(SrgbToLinear(124.0f / 255.0f), kGreenLinearB, 1e-6f);
    EXPECT_NEAR(SrgbToLinear(128.0f / 255.0f), kGreyLinear, 1e-6f);
    EXPECT_FLOAT_EQ(SrgbToLinear(0.0f), 0.0f);
    EXPECT_FLOAT_EQ(SrgbToLinear(1.0f), 1.0f);
    EXPECT_NEAR(LinearToSrgb(kGreyLinear), 128.0f / 255.0f, 1e-6f);
    EXPECT_NEAR(LinearToSrgb(-kGreyLinear), -128.0f / 255.0f, 1e-6f); // extended symmetrically
}

TEST(ColorSpaceTest, everyByteSurvivesALinearRoundTrip) {
    for (int byte = 0; byte < 256; ++byte) {
        const float linear = SrgbToLinear(static_cast<float>(byte) / 255.0f);
        EXPECT_EQ(byte, QuantizeUnorm8(LinearToSrgb(linear))) << "byte " << byte;
    }
}

TEST(ColorSpaceTest, quantizeRoundsAndClamps) {
    EXPECT_EQ(51, QuantizeUnorm8(0.2015563f));   // 51.40
    EXPECT_EQ(152, QuantizeUnorm8(0.5960f));     // 151.98: truncation would give 151
    EXPECT_EQ(255, QuantizeUnorm8(0.99999994f)); // truncation would give 254
    EXPECT_EQ(0, QuantizeUnorm8(-0.5f));
    EXPECT_EQ(255, QuantizeUnorm8(2.0f));
    EXPECT_EQ(0, QuantizeUnorm8(std::nanf("")));
}

TEST(ColorSpaceTest, convertsColorPropertiesAndVertexColorsButNotAlphaOrOtherProperties) {
    std::unique_ptr<aiScene> scene(MakeTriangleScene(aiColor4D(0.0f, 152.0f / 255, 124.0f / 255, 0.5f), true));
    ConvertSceneColors(scene.get(), ColorEncoding::SRGB, ColorEncoding::Linear);

    const aiColor4D diffuse = Diffuse(scene.get());
    EXPECT_NEAR(diffuse.g, kGreenLinearG, 1e-6f);
    EXPECT_NEAR(diffuse.b, kGreenLinearB, 1e-6f);
    EXPECT_FLOAT_EQ(diffuse.a, 0.5f);
    aiColor4D base;
    ASSERT_EQ(aiReturn_SUCCESS, scene->mMaterials[0]->Get(AI_MATKEY_BASE_COLOR, base));
    EXPECT_NEAR(base.g, kGreenLinearG, 1e-6f);
    float shininess = 0.0f;
    ASSERT_EQ(aiReturn_SUCCESS, scene->mMaterials[0]->Get(AI_MATKEY_SHININESS, shininess));
    EXPECT_FLOAT_EQ(shininess, 0.5f);
    EXPECT_NEAR(scene->mMeshes[0]->mColors[0][2].g, kGreenLinearG, 1e-6f);
    EXPECT_FLOAT_EQ(scene->mMeshes[0]->mColors[0][2].a, 0.5f);
}

TEST(ColorSpaceTest, conversionIsANoOpBetweenNonSrgbEncodings) {
    std::unique_ptr<aiScene> scene(MakeTriangleScene(aiColor4D(0.0f, kGreenLinearG, kGreenLinearB, 1.0f), true));
    ConvertSceneColors(scene.get(), ColorEncoding::Linear, ColorEncoding::Native);
    ConvertSceneColors(scene.get(), ColorEncoding::Linear, ColorEncoding::Linear);
    EXPECT_FLOAT_EQ(Diffuse(scene.get()).g, kGreenLinearG);
}

TEST(ColorSpaceTest, scopedEncodingConvertsThenRestoresTheOriginalBuffers) {
    std::unique_ptr<aiScene> scene(MakeTriangleScene(aiColor4D(0.0f, kGreenLinearG, kGreenLinearB, 1.0f), true));
    aiColor4D *const originalColors = scene->mMeshes[0]->mColors[0];
    {
        ScopedSceneColorEncoding guard(scene.get(), ColorEncoding::SRGB);
        EXPECT_NEAR(Diffuse(scene.get()).g, 152.0f / 255, 1e-6f);
        EXPECT_NE(originalColors, scene->mMeshes[0]->mColors[0]);
        EXPECT_NEAR(scene->mMeshes[0]->mColors[0][0].g, 152.0f / 255, 1e-6f);
    }
    EXPECT_EQ(originalColors, scene->mMeshes[0]->mColors[0]);
    EXPECT_FLOAT_EQ(Diffuse(scene.get()).g, kGreenLinearG); // bit-identical, not a lossy round trip
    EXPECT_FLOAT_EQ(scene->mMeshes[0]->mColors[0][0].g, kGreenLinearG);
}

#ifndef ASSIMP_BUILD_NO_EXPORT
// Each format declares one encoding for both directions, so its own round trip cannot shift colour.
TEST(ColorSpaceTest, everyFormatWithAnImporterAndAnExporterDeclaresOneEncoding) {
    Exporter exporter;
    Importer importer;
    size_t compared = 0;
    for (size_t i = 0; i < exporter.GetExportFormatCount(); ++i) {
        const aiExportFormatDesc *desc = exporter.GetExportFormatDescription(i);
        BaseImporter *reader = importer.GetImporter(desc->fileExtension);
        if (reader == nullptr) {
            continue;
        }
        SCOPED_TRACE(desc->id);
        EXPECT_EQ(static_cast<int>(reader->GetColorEncoding()), static_cast<int>(exporter.GetExportFormatColorEncoding(i)));
        ++compared;
    }
    EXPECT_GT(compared, 0u);
}
#endif

#if !defined(ASSIMP_BUILD_NO_EXPORT) && !defined(ASSIMP_BUILD_NO_OBJ_EXPORTER)
TEST(ColorSpaceTest, objExportWritesSrgbAndLeavesTheCallerSceneLinear) {
    std::unique_ptr<aiScene> scene(MakeTriangleScene(aiColor4D(kGreyLinear, kGreyLinear, kGreyLinear, 1.0f), false));
    Exporter exporter;
    const aiExportDataBlob *blob = exporter.ExportToBlob(scene.get(), "obj");
    ASSERT_NE(nullptr, blob);

    std::string mtl;
    for (const aiExportDataBlob *b = blob; b != nullptr; b = b->next) {
        const std::string text(static_cast<const char *>(b->data), b->size);
        if (text.find("newmtl") != std::string::npos) {
            mtl = text;
        }
    }
    const size_t kd = mtl.find("Kd ");
    ASSERT_NE(std::string::npos, kd) << mtl;
    std::istringstream values(mtl.substr(kd + 3));
    float r = 0, g = 0, b = 0;
    values >> r >> g >> b;
    EXPECT_NEAR(r, 128.0f / 255, 1e-5f);
    EXPECT_NEAR(g, 128.0f / 255, 1e-5f);

    EXPECT_FLOAT_EQ(Diffuse(scene.get()).r, kGreyLinear);
}
#endif

#if !defined(ASSIMP_BUILD_NO_EXPORT) && !defined(ASSIMP_BUILD_NO_GLTF_EXPORTER) && !defined(ASSIMP_BUILD_NO_GLTF2_EXPORTER)
TEST(ColorSpaceTest, gltfExportWritesTheLinearValuesUnchanged) {
    std::unique_ptr<aiScene> scene(MakeTriangleScene(aiColor4D(0.0f, kGreenLinearG, kGreenLinearB, 1.0f), false));
    Exporter exporter;
    const aiExportDataBlob *blob = exporter.ExportToBlob(scene.get(), "gltf2");
    ASSERT_NE(nullptr, blob);
    const std::string json(static_cast<const char *>(blob->data), blob->size);
    const size_t factor = json.find("\"baseColorFactor\"");
    ASSERT_NE(std::string::npos, factor) << json;
    const size_t open = json.find('[', factor);
    std::string numbers = json.substr(open + 1, json.find(']', open) - open - 1);
    for (char &c : numbers) {
        if (c == ',') {
            c = ' ';
        }
    }
    std::istringstream values(numbers);
    float r = 1, g = 0, b = 0;
    values >> r >> g >> b;
    EXPECT_NEAR(g, kGreenLinearG, 1e-5f);
    EXPECT_NEAR(b, kGreenLinearB, 1e-5f);
}
#endif

#ifndef ASSIMP_BUILD_NO_PLY_IMPORTER
TEST(ColorSpaceTest, srgbImporterStoresLinearColors) {
    static const char ply[] =
            "ply\nformat ascii 1.0\nelement vertex 3\nproperty float x\nproperty float y\nproperty float z\n"
            "property uchar red\nproperty uchar green\nproperty uchar blue\nproperty uchar alpha\n"
            "element face 1\nproperty list uchar int vertex_indices\nend_header\n"
            "0 0 0 0 152 124 255\n1 0 0 0 152 124 255\n0 1 0 0 152 124 255\n3 0 1 2\n";
    Importer importer;
    const aiScene *scene = importer.ReadFileFromMemory(ply, sizeof(ply) - 1, 0, "ply");
    ASSERT_NE(nullptr, scene) << importer.GetErrorString();
    ASSERT_TRUE(scene->mMeshes[0]->HasVertexColors(0));
    EXPECT_NEAR(scene->mMeshes[0]->mColors[0][0].g, kGreenLinearG, 1e-5f);
    EXPECT_NEAR(scene->mMeshes[0]->mColors[0][0].b, kGreenLinearB, 1e-5f);
    EXPECT_FLOAT_EQ(scene->mMeshes[0]->mColors[0][0].a, 1.0f);
}
#endif

#if !defined(ASSIMP_BUILD_NO_EXPORT) && !defined(ASSIMP_BUILD_NO_PLY_EXPORTER) && !defined(ASSIMP_BUILD_NO_PLY_IMPORTER)
// The PLY header must declare each vertex property the writer emits, or a reader misaligns every
// column after the position: vertex colours and texture coordinates must survive a round trip.
TEST(ColorSpaceTest, plyExportRoundTripsVertexColorsAndTextureCoordinates) {
    for (const char *format : { "ply", "plyb" }) {
        SCOPED_TRACE(format);
        std::unique_ptr<aiScene> scene(MakeTriangleScene(aiColor4D(0.0f, kGreenLinearG, kGreenLinearB, 1.0f), true));
        aiMesh *mesh = scene->mMeshes[0];
        mesh->mNumUVComponents[0] = 2;
        mesh->mTextureCoords[0] = new aiVector3D[3]{ aiVector3D(0.25f, 0.5f, 0), aiVector3D(0.75f, 0.5f, 0), aiVector3D(0.25f, 1, 0) };

        Exporter exporter;
        const aiExportDataBlob *blob = exporter.ExportToBlob(scene.get(), format);
        ASSERT_NE(nullptr, blob) << exporter.GetErrorString();
        const std::string header(static_cast<const char *>(blob->data), std::min<size_t>(blob->size, 512));
        EXPECT_NE(std::string::npos, header.find(" s\n")) << header;
        EXPECT_NE(std::string::npos, header.find("property uchar red\n")) << header;

        Importer importer;
        const aiScene *read = importer.ReadFileFromMemory(blob->data, blob->size, 0, "ply");
        ASSERT_NE(nullptr, read) << importer.GetErrorString();
        const aiMesh *back = read->mMeshes[0];
        ASSERT_TRUE(back->HasVertexColors(0));
        ASSERT_TRUE(back->HasTextureCoords(0));
        EXPECT_NEAR(back->mColors[0][0].g, kGreenLinearG, 1e-5f);
        EXPECT_NEAR(back->mColors[0][0].b, kGreenLinearB, 1e-5f);
        EXPECT_FLOAT_EQ(back->mColors[0][0].a, 1.0f);
        EXPECT_FLOAT_EQ(back->mTextureCoords[0][1].x, 0.75f);
        EXPECT_FLOAT_EQ(back->mTextureCoords[0][1].y, 0.5f);
    }
}
#endif
