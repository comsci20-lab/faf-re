// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "remote/client/OwnUnitPredictor.h"

// Added in our engine implementation, server mode (docs/servers/CLIENT_SERVER.md "Own units on the client"): how an own
// unit moves and whether it may be shown ahead, from its blueprint and its data as the client holds them. One rule for
// the game's driver and the probe that measures the prediction.

namespace moho
{
  struct REntityBlueprint;
  struct SSTIEntityVariableData;
  enum class EUnitCommandType : std::int32_t;
} // namespace moho

namespace scfa::remote::client
{
  /** One of `army`'s units (the unit family, the id's source bits the army's). */
  [[nodiscard]] bool IsArmyUnitId(std::uint32_t id, std::int32_t army) noexcept;

  /** A unit's multipliers of its blueprint's motion, as its attributes hold them (`CSyncRebuilder::SHeldView`). */
  struct SMotionMults
  {
    float speed = 1.0f;
    float acceleration = 1.0f; // of the brake too
    float turn = 1.0f;
  };

  /**
   * `motion` scaled as the sim's steering scales a unit's blueprint values (the brake by the acceleration's
   * multiplier). A multiplier that isn't a positive number (one the view never gave) counts as 1.
   */
  [[nodiscard]] inline SPredictMotion ScaleMotion(
    SPredictMotion motion,
    const SMotionMults& mults
  ) noexcept
  {
    const auto scale = [](const float mult) {
      return mult > 0.0f && mult < 1.0e6f ? mult : 1.0f;
    };
    motion.maxSpeed *= scale(mults.speed);
    motion.acceleration *= scale(mults.acceleration);
    motion.brake *= scale(mults.acceleration);
    motion.turnRateDegrees *= scale(mults.turn);
    return motion;
  }

  /**
   * The unit's motion from its blueprint (`Physics`, or `Air` for a hover aircraft), scaled by its multipliers; `leads`
   * only for a free mobile unit that isn't a winged aircraft or a transport. A null blueprint or a non-unit: none.
   */
  [[nodiscard]] SPredictMotion PredictMotionOf(
    const moho::REntityBlueprint* blueprint,
    bool isUnit,
    const moho::SSTIEntityVariableData& data,
    const SMotionMults& mults = {}
  );

  /** Whether an order of `type` sends its units towards its target and no nearer than they need (an approach). */
  [[nodiscard]] bool IsApproachOrder(moho::EUnitCommandType type) noexcept;

  /**
   * How near to its target's middle an approach order of `type` has to bring a unit, and no nearer than the sim asks:
   * for an attack its longest weapon range (any weapon in range holds the unit); for the others its build distance
   * plus its own size and `targetExtent`, as the sim's range gates add them. Negative: not predicted for that unit
   * (no weapon, or a unit the sim refuses the order for: one that can't build, reclaim, repair or capture).
   */
  [[nodiscard]] float
  PredictReachOf(const moho::REntityBlueprint* blueprint, bool isUnit, moho::EUnitCommandType type, float targetExtent);

  /** The size the sim's range gates count for a target: the longer side of its footprint, or of a unit's skirt. */
  [[nodiscard]] float TargetExtentOf(const moho::REntityBlueprint* blueprint, bool isUnit) noexcept;
} // namespace scfa::remote::client
