// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include "moho/sim/COGrid.h"

namespace moho
{
  class Sim;
  class Unit;

  /**
   * Engine addition (`sim_ParallelTargetGather`): the gathers of `Unit::UpdateBlipsInRange` ahead of time. A unit's
   * search repeats every few ticks; the step it is due in, a worker gathers the units around it before the army ticks
   * run. The search takes that result only when the unit asks for the same place and radius and no unit has moved in
   * the grid or been placed elsewhere since (`gUnitPlacesVersion`); else it gathers as before. So it only ever saves
   * work.
   */
  void GATHER_PrepareTargets(Sim& sim);

  /// The prepared gather of `unit` if it is what `EntitiesAroundPoint` would return now, else null.
  [[nodiscard]] const gpg::core::FastVectorN<CollisionResult, 10>*
  GATHER_TakeTargets(const Unit& unit, float radius, const Wm3::Vector3f& center);

  /// Notes a search, so the next one can be prepared. `lastTick` is the tick of the search before it.
  void GATHER_NoteTargets(const Unit& unit, float radius, std::uint32_t tick, std::uint32_t lastTick);
} // namespace moho
