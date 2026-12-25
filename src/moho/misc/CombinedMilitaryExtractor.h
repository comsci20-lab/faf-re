// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/misc/RangeExtractor.h"

namespace moho
{
  class CombinedMilitaryExtractor : public RangeExtractor
  {
  public:
    ~CombinedMilitaryExtractor() override;

    /**
     * Blueprint path is intentionally disabled for this overlay extractor.
     */
    [[nodiscard]] bool Range(
      SRangeExtractionPayload* outRange,
      const RUnitBlueprint* unitBlueprint,
      const moho::math::Vector3f& center
    ) const override;

    /**
     * Uses factory overlay range for `OVERLAYMISC` units when available;
     * otherwise falls back to all-weapon range extraction.
     */
    [[nodiscard]] bool
    Extract(SRangeExtractionPayload* outRange, const UserEntity* userEntity, float interpolationAlpha) const override;
  };

} // namespace moho
