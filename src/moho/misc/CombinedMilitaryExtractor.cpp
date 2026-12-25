// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/misc/CombinedMilitaryExtractor.h"
#include "moho/entity/UserEntity.h"
#include <cstdint>

namespace
{
  constexpr std::int32_t kWeaponRangeCategoryAll = 6;
}

namespace moho
{
  CombinedMilitaryExtractor::~CombinedMilitaryExtractor() = default;

  bool CombinedMilitaryExtractor::Range(
    SRangeExtractionPayload* const /*outRange*/,
    const RUnitBlueprint* const /*unitBlueprint*/,
    const moho::math::Vector3f& /*center*/
  ) const
  {
    return false;
  }

  bool CombinedMilitaryExtractor::Extract(
    SRangeExtractionPayload* const outRange,
    const UserEntity* const userEntity,
    const float interpolationAlpha
  ) const
  {
    if (!outRange || !userEntity) {
      return false;
    }

    // An `OVERLAYMISC` unit reports its assist radius and nothing else.
    float assistRadius = 0.0f;
    if (TryGetAssistOverlayRadius(userEntity, &assistRadius)) {
      return StoreRangeAtEntity(outRange, *userEntity, interpolationAlpha, assistRadius);
    }

    float innerRadius = 0.0f;
    float outerRadius = 0.0f;
    if (!TryGetWeaponRangeByCategory(userEntity, kWeaponRangeCategoryAll, &innerRadius, &outerRadius)) {
      return false;
    }

    return StoreRangeAtEntity(outRange, *userEntity, interpolationAlpha, outerRadius, innerRadius);
  }
} // namespace moho
