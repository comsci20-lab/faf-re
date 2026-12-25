// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/misc/RangeExtractor.h"

namespace moho
{
  class MiscellaneousExtractor : public RangeExtractor
  {
  public:
    ~MiscellaneousExtractor() override;

    /**
     * Emits the positive staging-platform or guard overlay range from blueprint AI data.
     */
    [[nodiscard]] bool Range(
      SRangeExtractionPayload* outRange,
      const RUnitBlueprint* unitBlueprint,
      const moho::math::Vector3f& center
    ) const override;

    /**
     * Emits runtime staging-platform/guard overlay radius from the factory queue.
     */
    [[nodiscard]] bool
    Extract(SRangeExtractionPayload* outRange, const UserEntity* userEntity, float interpolationAlpha) const override;
  };

} // namespace moho
