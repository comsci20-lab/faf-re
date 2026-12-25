// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/math/Vector3.h"

namespace fa
{
  struct string;
}

namespace moho
{
  class UserEntity;
  class UserUnit;
  struct RUnitBlueprint;

  /**
   * Range payload used by world overlay extraction:
   * `{centerX, centerZ, innerRadius, outerRadius}`.
   */
  struct SRangeExtractionPayload
  {
    float centerX;
    float centerZ;
    float innerRadius;
    float outerRadius;
  };

  class RangeExtractor
  {
  public:
    virtual ~RangeExtractor() = 0;

    [[nodiscard]] virtual bool Range(
      SRangeExtractionPayload* outRange,
      const RUnitBlueprint* unitBlueprint,
      const moho::math::Vector3f& center
    ) const = 0;

    [[nodiscard]] virtual bool
    Extract(SRangeExtractionPayload* outRange, const UserEntity* userEntity, float interpolationAlpha) const = 0;

  protected:
    [[nodiscard]] static float ResolvePositiveRadius(float preferredRadius, float fallbackRadius) noexcept;

    [[nodiscard]] static bool StoreRangeAtCenter(
      SRangeExtractionPayload* outRange,
      const moho::math::Vector3f& center,
      float outerRadius,
      float innerRadius = 0.0f
    ) noexcept;

    [[nodiscard]] static bool StoreRangeAtEntity(
      SRangeExtractionPayload* outRange,
      const UserEntity& userEntity,
      float interpolationAlpha,
      float outerRadius,
      float innerRadius = 0.0f
    );

    /**
     * The assist/build radius an `OVERLAYMISC` unit advertises, or false when the entity is not one. An earlier pass
     * read those two offsets off the unit's factory command queue through a layout stand-in.
     */
    [[nodiscard]] static bool TryGetAssistOverlayRadius(const UserEntity* userEntity, float* outRadius) noexcept;

    [[nodiscard]] static bool
    TryGetIntelRanges(const UserEntity* userEntity, float* outOmniRange, float* outRadarRange, float* outSonarRange);

    [[nodiscard]] static bool TryGetWeaponRangeByCategory(
      const UserEntity* userEntity,
      std::int32_t rangeCategoryFilter,
      float* outInnerRadius,
      float* outOuterRadius
    );
  };

  /**
   * Rebuilds the global blueprint range-extractor registry and installs
   * all known extractor instances by blueprint key.
   */
  void InitializeBlueprintExtractors();

  /**
   * Looks up a registered extractor by blueprint range key and returns
   * the associated instance, or `nullptr` when no mapping exists.
   */
  [[nodiscard]] RangeExtractor* GetRangeExtractor(const fa::string& extractorName);

} // namespace moho
