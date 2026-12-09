// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include <cstdint>

namespace moho
{
  class Unit;
  struct SNavGoal;

  /**
   * Engine additions, not in the binary (flow-field pathing, `EScfaSimFix::FlowFieldPathing`): crowds that reach their
   * goal stop instead of pushing for one spot.
   *
   * Build range stop. The repair (assist) task walks every engineer to one spot next to the target and tests the range
   * only when that walk ends, so a crowd of assisting engineers queues for spots while most of them are already close
   * enough to work. With the feature on, the task registers its target here when it starts the walk; the land
   * navigator asks every tick and ends the walk (as arrived) once the engineer is within build range and the crowd
   * has held it still for a second.
   *
   * Crowd arrival. Units moved to one point all walk to the same cell, and all but the first circle it for as long as
   * the order lasts. The land navigator ends the walk (as arrived) of a unit the crowd has held still for a second
   * when it is within reach of its goal: a radius that grows with the number of units that have arrived there.
   *
   * Lookups only, keyed by entity id or goal: nothing walks the tables in an order that reaches the sim.
   */
  void NAV_SetBuildRangeStop(const Unit& builder, const Unit& target);

  /// Drops `builder`'s entry, if any.
  void NAV_ClearBuildRangeStop(const Unit& builder);

  /// Whether `builder` has an entry, is within build range of its target and has been held still for a second.
  [[nodiscard]] bool NAV_InBuildRangeStop(const Unit& builder);

  /// The same range measure the repair task uses: planar distance less both footprints' larger sides.
  [[nodiscard]] float NAV_BuildRangeGap(const Unit& builder, const Unit& target);

  /// Called by the land navigator every tick of a walk: whether `unit`, held still for a second, is close enough
  /// to `goal` for the number of units that already arrived there.
  [[nodiscard]] bool NAV_CrowdArrived(const Unit& unit, const SNavGoal& goal);

  /// Counts an arrival at `goal` (any walk that ends there, by the path or by `NAV_CrowdArrived`).
  void NAV_NoteArrival(const Unit& unit, const SNavGoal& goal);

  /// Drops `unit`'s stall record when its walk ends.
  void NAV_ForgetWalk(const Unit& unit);

  /// Drops every record (a game begins): what one game left must not reach the next.
  void NAV_ResetSession();

  /**
   * Formation settle. A formation move ends only when every ground unit stands within its arrival distance of its
   * slot, facing the formation's way; in a crowd a few never get there, and all of them keep steering for their
   * slots for as long as the order lasts. Called by the formation's arrival check every tick, with how many of the
   * units it checks (`checked`) stand within twice that distance (`nearCount`): once at least 80 % have for
   * `kFormationSettleTicks` ticks in a row, the group counts as arrived. Keyed by the group leader's entity id and the
   * tick, so a record that missed a tick starts again.
   */
  [[nodiscard]] bool NAV_FormationSettled(std::uint32_t leaderId, std::uint32_t tick, int nearCount, int checked);
  inline constexpr std::int32_t kFormationSettleTicks = 30;

  /// What the feature's crowd rules do (`path_AssistSpread`, for measuring; every player the same): bit 0 picks the
  /// assist spot at the edge of build range (`Unit::PrepareMoveWithinReach`), bit 1 the build range stop, bit 2 the
  /// crowd arrival.
  inline constexpr int kAssistSpreadOuterSpot = 1;
  inline constexpr int kAssistSpreadRangeStop = 2;
  inline constexpr int kCrowdArrival = 4;
  [[nodiscard]] int NAV_AssistSpread() noexcept;
} // namespace moho
