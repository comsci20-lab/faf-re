// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/misc/RangeExtractor.h"

namespace moho
{
  struct RUnitBlueprint;

  class WeaponExtractor : public RangeExtractor
  {
  public:
    std::int32_t mRangeCategory = 0;

    ~WeaponExtractor() override;

    /**
     * Scans weapon-blueprint lanes matching `mRangeCategory` and emits
     * `{center.x, center.z, minRange, maxRange}`.
     */
    [[nodiscard]] bool Range(
      SRangeExtractionPayload* outRange,
      const RUnitBlueprint* unitBlueprint,
      const moho::math::Vector3f& center
    ) const override;

    /**
     * Queries runtime weapon min/max range for `mRangeCategory` and emits
     * `{interp.x, interp.z, minRange, maxRange}`.
     */
    [[nodiscard]] bool
    Extract(SRangeExtractionPayload* outRange, const UserEntity* userEntity, float interpolationAlpha) const override;

    [[nodiscard]] static bool ResolveWeaponCategoryRange(
      float* outInnerRadius,
      float* outOuterRadius,
      const RUnitBlueprint& unitBlueprint,
      std::int32_t rangeCategoryFilter
    ) noexcept;
  };

} // namespace moho
