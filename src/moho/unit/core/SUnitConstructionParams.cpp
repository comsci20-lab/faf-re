// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/core/SUnitConstructionParams.h"

namespace moho
{
  /**
   * Initializes one unit-construction payload from full transform/layer/owner
   * inputs and disables fixed-elevation only for zero layer.
   */
  SUnitConstructionParams::SUnitConstructionParams(
    const std::int32_t layer,
    const VTransform& transform,
    CArmyImpl* const army,
    const RUnitBlueprint* const blueprint,
    Unit* const linkSourceUnit,
    const bool complete
  )
    : mArmy(army)
    , mBlueprint(blueprint)
    , mTransform(transform)
    , mUseLayerOverride(1)
    , mFixElevation(1)
    , mLayer(layer)
    , mLinkSourceUnit(linkSourceUnit)
    , mComplete(complete ? 1u : 0u)
  {
    if (layer == 0) {
      mFixElevation = 0;
    }
  }

  /**
   * Initializes one unit-construction payload with identity orientation,
   * caller position/layer, and source-unit completion metadata.
   */
  SUnitConstructionParams::SUnitConstructionParams(
    const std::int32_t layer,
    const moho::math::Vector3f& position,
    CArmyImpl* const army,
    const RUnitBlueprint* const blueprint,
    Unit* const linkSourceUnit,
    const bool complete
  )
    : mArmy(army)
    , mBlueprint(blueprint)
    , mTransform{}
    , mUseLayerOverride(0)
    , mFixElevation(1)
    , mLayer(layer)
    , mLinkSourceUnit(linkSourceUnit)
    , mComplete(complete ? 1u : 0u)
  {
    mTransform.orient_ = moho::math::Quaternionf::Identity();
    mTransform.pos_ = position;
    if (layer == 0) {
      mFixElevation = 0;
    }
  }
} // namespace moho
