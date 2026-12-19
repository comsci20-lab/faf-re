// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstdint>

#include "remote/client/OwnUnitPredictor.h"

// Added in our engine implementation, server mode (docs/CLIENT_SERVER.md "Own units on the client"): how an own unit
// moves and whether it may be shown ahead, from its blueprint and its data as the client holds them. One rule for the
// game's driver and the probe that measures the prediction.

namespace moho
{
  struct REntityBlueprint;
  struct SSTIEntityVariableData;
} // namespace moho

namespace scfa::remote::client
{
  /** One of `army`'s units (the unit family, the id's source bits the army's). */
  [[nodiscard]] bool IsArmyUnitId(std::uint32_t id, std::int32_t army) noexcept;

  /**
   * The unit's motion from its blueprint's `Physics`; `leads` only for a mobile unit that isn't air, attached, being
   * built or dead. A null blueprint or a non-unit: nothing leads.
   */
  [[nodiscard]] SPredictMotion
  PredictMotionOf(const moho::REntityBlueprint* blueprint, bool isUnit, const moho::SSTIEntityVariableData& data);
} // namespace scfa::remote::client
