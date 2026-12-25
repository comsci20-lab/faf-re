// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/render/camera/VTransform.h"
#include "moho/math/Vector3.h"

namespace moho
{
  class CArmyImpl;
  struct RUnitBlueprint;
  class Unit;

  /**
   * Carries unit spawn/build parameters into Sim/Unit construction routines.
   */
  struct SUnitConstructionParams
  {
    /**
     * Initializes one unit-construction payload from full transform/layer/
     * owner inputs and applies the original layer-elevation gate.
     */
    SUnitConstructionParams(
      std::int32_t layer,
      const VTransform& transform,
      CArmyImpl* army,
      const RUnitBlueprint* blueprint,
      Unit* linkSourceUnit,
      bool complete
    );

    /**
     * Initializes one unit-construction payload from layer/position/owner
     * inputs, writes identity orientation, and configures elevation handling.
     */
    SUnitConstructionParams(
      std::int32_t layer,
      const moho::math::Vector3f& position,
      CArmyImpl* army,
      const RUnitBlueprint* blueprint,
      Unit* linkSourceUnit,
      bool complete
    );

    CArmyImpl* mArmy;
    const RUnitBlueprint* mBlueprint;
    VTransform mTransform;
    std::uint8_t mUseLayerOverride;
    std::uint8_t mFixElevation;
    std::int32_t mLayer;
    Unit* mLinkSourceUnit; // used for linked construction ownership in Unit ctor path
    std::uint8_t mComplete;
  };
} // namespace moho
