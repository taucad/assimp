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

/** @file ColorSpace.h
 *  @brief The colour-space contract of an aiScene.
 *
 *  Every colour held in an aiScene is linear Rec.709 (sRGB primaries, linear transfer): material
 *  colour properties (every key under `$clr.` plus `$mat.volume.attenuationColor`) and vertex
 *  colours (`aiMesh::mColors`, `aiAnimMesh::mColors`). Alpha is never transformed.
 *
 *  A file format declares its colour encoding once, and the same declaration serves its importer
 *  and its exporter: `BaseImporter::GetColorEncoding()` and `Exporter::ExportFormatEntry::mColorEncoding`.
 *  The library converts at exactly two places, after an importer returns (`BaseImporter::ReadFile`)
 *  and immediately before an exporter runs (`Exporter::Export`). Importers and exporters never
 *  convert colours themselves: they read and write the values in their file's own encoding.
 */
#pragma once
#ifndef AI_COLORSPACE_H_INC
#define AI_COLORSPACE_H_INC

#ifdef __GNUC__
#pragma GCC system_header
#endif

#include <cmath>
#include <cstdint>

namespace Assimp {

/** How a file format encodes colour values. */
enum class ColorEncoding {
    /** Display-referred sRGB (IEC 61966-2-1). The default: most interchange formats store display colours. */
    SRGB,
    /** Linear Rec.709, the scene's own working space (glTF, USD). No conversion. */
    Linear,
    /** The format dumps the in-memory scene verbatim (assjson, assbin, assxml). No conversion. */
    Native
};

/** Whether a format with this encoding needs conversion to or from the linear working space. */
inline bool NeedsColorConversion(ColorEncoding encoding) {
    return encoding == ColorEncoding::SRGB;
}

/** sRGB-encoded channel to linear, extended symmetrically beyond [0, 1]. */
inline float SrgbToLinear(float c) {
    const float a = std::fabs(c);
    const float l = a <= 0.04045f ? a / 12.92f : std::pow((a + 0.055f) / 1.055f, 2.4f);
    return c < 0.0f ? -l : l;
}

/** Linear channel to sRGB-encoded, extended symmetrically beyond [0, 1]. */
inline float LinearToSrgb(float c) {
    const float a = std::fabs(c);
    const float s = a <= 0.0031308f ? a * 12.92f : 1.055f * std::pow(a, 1.0f / 2.4f) - 0.055f;
    return c < 0.0f ? -s : s;
}

/** A [0, 1] channel as an 8-bit unsigned normalised value: clamped and rounded to nearest, never truncated. */
inline std::uint8_t QuantizeUnorm8(float c) {
    if (!(c > 0.0f)) {
        return 0; // also maps NaN to 0
    }
    if (c >= 1.0f) {
        return 255;
    }
    return static_cast<std::uint8_t>(std::lround(c * 255.0f));
}

} // namespace Assimp

#endif // AI_COLORSPACE_H_INC
