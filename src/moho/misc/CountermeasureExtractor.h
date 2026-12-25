// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/misc/RangeExtractor.h"

namespace moho
{
  class CountermeasureExtractor : public RangeExtractor
  {
  public:
    ~CountermeasureExtractor() override;

    /**
     * Uses shield radius when present, else scans countermeasure weapon lanes
     * and emits `{center.x, center.z, minRange, maxRange}`.
     */
    [[nodiscard]] bool Range(
      SRangeExtractionPayload* outRange,
      const RUnitBlueprint* unitBlueprint,
      const moho::math::Vector3f& center
    ) const override;

    /**
     * Uses factory overlay radius when available, otherwise falls back to
     * runtime countermeasure weapon min/max ranges.
     */
    [[nodiscard]] bool
    Extract(SRangeExtractionPayload* outRange, const UserEntity* userEntity, float interpolationAlpha) const override;
  };

} // namespace moho
