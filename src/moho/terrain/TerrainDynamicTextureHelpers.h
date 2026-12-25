// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <memory>

namespace moho
{
  class CD3DDynamicTextureSheet;

  /**
   * Creates one 128x1 dynamic texture sheet (`format = 18`), writes a cubic-blend lookup table into 128 RGBA texels,
   * unlocks the sheet, and returns retained ownership.
   */
  std::shared_ptr<CD3DDynamicTextureSheet> CreateTerrainCubicBlendLookupTexture();

  /**
   * Creates one 128x1 dynamic texture sheet (`format = 18`) through the non-tracked resource lane, writes the
   * cubic-blend lookup table into 128 RGBA texels, unlocks the sheet, and returns retained ownership.
   */
  std::shared_ptr<CD3DDynamicTextureSheet> CreateTerrainCubicBlendLookupTextureTransient();
} // namespace moho
