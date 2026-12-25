// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/ScreenQuadVertexSheet.h"
#include <algorithm>
#include <cstring>

#include "moho/render/ID3DVertexSheet.h"
#include "moho/render/ID3DVertexStream.h"

namespace
{
  /**
   * The unit quad both screen-quad builders start from.
   */
  constexpr moho::ScreenQuadVertex kUnitScreenQuad[moho::kScreenQuadVertexCount] = {
    {0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f},
    {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f},
    {1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f},
    {1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f},
  };
} // namespace

namespace moho
{
  void FillScreenQuadVertexSheet(
    ID3DVertexSheet& vertexSheet,
    const float scaleX,
    const float scaleY,
    const float scaleU,
    const float scaleV
  )
  {
    ID3DVertexStream* const vertexStream = vertexSheet.GetVertStream(0U);
    auto* const vertices = static_cast<ScreenQuadVertex*>(vertexStream->Lock(0, kScreenQuadVertexCount, false, false));

    // Raw GPU upload: static screen-quad vertex blob into the locked stream.
    std::copy(std::begin(kUnitScreenQuad), std::end(kUnitScreenQuad), vertices);

    for (int index = 0; index < kScreenQuadVertexCount; ++index) {
      ScreenQuadVertex& vertex = vertices[index];
      vertex.x *= scaleX;
      vertex.y *= scaleY;
      vertex.u *= scaleU;
      vertex.v *= scaleV;
    }

    vertexStream->Unlock();
  }
} // namespace moho
