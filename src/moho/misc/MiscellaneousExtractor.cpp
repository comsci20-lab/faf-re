// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/misc/MiscellaneousExtractor.h"

#include "moho/entity/UserEntity.h"
#include "moho/resource/blueprints/RUnitBlueprint.h"
#include "moho/unit/core/IUnit.h"
#include "moho/unit/core/UserUnit.h"

namespace moho
{
  MiscellaneousExtractor::~MiscellaneousExtractor() = default;

  bool MiscellaneousExtractor::Range(
    SRangeExtractionPayload* const outRange,
    const RUnitBlueprint* const unitBlueprint,
    const moho::math::Vector3f& center
  ) const
  {
    if (!outRange || !unitBlueprint) {
      return false;
    }

    const float radius =
      ResolvePositiveRadius(unitBlueprint->AI.StagingPlatformScanRadius, unitBlueprint->AI.GuardScanRadius);
    return StoreRangeAtCenter(outRange, center, radius);
  }

  /**
   * Takes the same two blueprint AI radii `Range` reads, but for a live unit: `IUnit::GetBlueprint` (slot 7) then the
   * staging-platform radius, falling back to the guard radius when it is not positive.
   */
  bool MiscellaneousExtractor::Extract(
    SRangeExtractionPayload* const outRange,
    const UserEntity* const userEntity,
    const float interpolationAlpha
  ) const
  {
    if (!outRange || !userEntity) {
      return false;
    }

    const UserUnit* const userUnit = userEntity->IsUserUnit();
    if (userUnit == nullptr) {
      return false;
    }

    const RUnitBlueprint* const unitBlueprint = static_cast<const IUnit*>(userUnit)->GetBlueprint();
    if (unitBlueprint == nullptr) {
      return false;
    }

    const float radius =
      ResolvePositiveRadius(unitBlueprint->AI.StagingPlatformScanRadius, unitBlueprint->AI.GuardScanRadius);
    return StoreRangeAtEntity(outRange, *userEntity, interpolationAlpha, radius);
  }
} // namespace moho
