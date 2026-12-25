// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/collision/IntelExtractor.h"

#include <algorithm>

#include "moho/entity/UserEntity.h"
#include "moho/resource/blueprints/RUnitBlueprint.h"

namespace moho
{
  /**
   * Scalar deleting destructor body that resets base vptr to `RangeExtractor`
   * and conditionally deletes storage.
   */
  IntelExtractor::~IntelExtractor() = default;

  /**
   * Computes max active intel radius from blueprint lanes (`RadarRadius`, `SonarRadius`, `OmniRadius`,
   * `RadarStealthFieldRadius`) then emits `{center.x, center.z, 0, radius}`.
   */
  bool IntelExtractor::Range(
    SRangeExtractionPayload* const outRange,
    const RUnitBlueprint* const unitBlueprint,
    const moho::math::Vector3f& center
  ) const
  {
    const float radarRange = static_cast<float>(unitBlueprint->Intel.RadarRadius);
    const float sonarRange = static_cast<float>(unitBlueprint->Intel.SonarRadius);
    const float omniRange = static_cast<float>(unitBlueprint->Intel.OmniRadius);
    const float radarStealthFieldRange = static_cast<float>(unitBlueprint->Intel.RadarStealthFieldRadius);

    const float range = std::max(std::max(radarRange, sonarRange), std::max(omniRange, radarStealthFieldRange));
    return StoreRangeAtCenter(outRange, center, range);
  }

  /**
   * Reads intel tuple from user-unit (`omni`, `radar`, `sonar`),
   * selects max active range, then emits `{interp.x, interp.z, 0, range}`.
   */
  bool IntelExtractor::Extract(
    SRangeExtractionPayload* const outRange,
    const UserEntity* const userEntity,
    const float interpolationAlpha
  ) const
  {
    float omniRange = 0.0f;
    float radarRange = 0.0f;
    float sonarRange = 0.0f;
    if (!TryGetIntelRanges(userEntity, &omniRange, &radarRange, &sonarRange)) {
      return false;
    }

    const float range = std::max(std::max(omniRange, radarRange), sonarRange);
    return StoreRangeAtEntity(outRange, *userEntity, interpolationAlpha, range);
  }
} // namespace moho
