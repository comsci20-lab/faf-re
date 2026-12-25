// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <memory>
#include "moho/render/textures/CD3DBatchTexture.h"

namespace moho
{
  /**
   * Stores one baked glyph texture plus per-glyph axis extents and advance data
   * consumed by prim-batcher text draw paths.
   */
  struct CD3DFontCharInfo
  {
    std::shared_ptr<CD3DBatchTexture> mTex;
    float mV2 = 0.0f;
    float mV3 = 0.0f;
    float mV4 = 0.0f;
    float mV5 = 0.0f;
    float mAdvance = 0.0f;
  };
} // namespace moho
