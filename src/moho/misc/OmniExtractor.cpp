// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/misc/OmniExtractor.h"

#include "moho/entity/UserEntity.h"
#include "moho/resource/blueprints/RUnitBlueprint.h"

namespace moho
{
  OmniExtractor::~OmniExtractor() = default;

  bool OmniExtractor::Range(
    SRangeExtractionPayload* const outRange,
    const RUnitBlueprint* const unitBlueprint,
    const moho::math::Vector3f& center
  ) const
  {
    if (!outRange || !unitBlueprint) {
      return false;
    }

    const float radius = static_cast<float>(unitBlueprint->Intel.OmniRadius);
    return StoreRangeAtCenter(outRange, center, radius);
  }

  bool OmniExtractor::Extract(
    SRangeExtractionPayload* const outRange,
    const UserEntity* const userEntity,
    const float interpolationAlpha
  ) const
  {
    if (!outRange || !userEntity) {
      return false;
    }

    float omniRange = 0.0f;
    float radarRange = 0.0f;
    float sonarRange = 0.0f;
    if (!TryGetIntelRanges(userEntity, &omniRange, &radarRange, &sonarRange)) {
      return false;
    }

    return StoreRangeAtEntity(outRange, *userEntity, interpolationAlpha, omniRange);
  }
} // namespace moho
