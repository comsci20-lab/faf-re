// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include <atomic>
#include <cstddef>

namespace moho
{
  class CAiPathFinder;
  class Sim;

  /**
   * Engine addition, not in the binary (`sim_ParallelPath`, 64-bit, with sim workers): the armies' path searches run
   * ahead on the sim workers while their army's task stages go on.
   *
   * A navigator queues its path finder on its army's path queue during the army's tick (CAiPathFinder::QueueSearch),
   * and the army's `PathQueue::Work` serves the queue at the end of the same tick. While the armies tick, each queued
   * finder's search is handed to a sim stream worker at once: it runs to its end on the worker's own search state and
   * writes nothing the sim reads; the result path, the expansions spent, the closest cell, every traversability answer
   * the search asked for and the finder inputs it read are kept. A dirty cluster stops it (the search on its turn
   * rebuilds the cluster and is charged for it).
   *
   * On the army's turn, `Work` takes a search run ahead while its finder is the one the serial loop would start (the
   * queue's front, nothing in flight), nothing wrote the finder since it was queued, the inputs are the same, no
   * cluster was dirtied since, every traversability answer is the same when asked again now, and the budget left is
   * larger than its expansions (so the serial search would end within this tick). Taking it does what the serial loop
   * does around the search: the query begins, the budget and counters end as the search left them, and the path is
   * handed to the traveler in the same call. Anything else is served by the serial loop from there. The same paths
   * reach the same travelers in the same order on the same tick.
   *
   * Before the sim thread writes a finder (PATH_AheadFinderWrite), a cluster map, or the unit occupation grid, or Lua
   * calls an engine function, the searches that may read it finish.
   */
  extern bool sim_ParallelPath;

  /// `sim_ParallelPathCheck`: the searches still run ahead, but every search runs on its turn as well and a kept one
  /// that would have been taken is compared with it (`PATHAHEAD mismatch` lines, counts every 500 armies phases).
  extern bool sim_ParallelPathCheck;

  /// `sim_ParallelPathNoWait`, `sim_ParallelPathWarm`, `sim_ParallelPathCancel` (docs/SWITCHES.md).
  extern bool sim_ParallelPathNoWait;
  extern bool sim_ParallelPathWarm;
  extern bool sim_ParallelPathCancel;
  extern bool sim_ParallelPathBarrierCancel;

  /// Before the armies tick (sim thread).
  void PATH_BeginArmiesPhase(Sim& sim);

  /// Before army `armyIndex` ticks: its job is finished or dropped.
  void PATH_BeforeArmyTick(std::size_t armyIndex);

  /// After the armies tick: every job finished or dropped, the kept searches forgotten.
  void PATH_EndArmiesPhase();

  /// `finder` was just queued on its army's path queue (end of CAiPathFinder::QueueSearch): its search may run ahead.
  void PATH_AheadQueued(CAiPathFinder& finder);

  /// The sim thread is about to write `finder`: a search of it running ahead finishes first and is not taken.
  /// `structural`: a list or unit the search walks changes, so a running search finishes first; otherwise (plain
  /// fields) the search is only marked not to be taken.
  void PATH_AheadFinderWrite(const CAiPathFinder& finder, bool structural = false);

  /// True while jobs may be running (sim thread writes it, any thread reads it).
  extern std::atomic<bool> gPathAheadActive;

  /// What makes the sim thread wait for the searches running ahead (counted per cause).
  enum class EPathAheadWrite : int
  {
    ClusterMap = 0,
    LuaCall = 1,
    UnitGrid = 2,
  };

  /// Out of line part of PATH_AheadBarrier.
  void PATH_AheadBarrierSlow(EPathAheadWrite cause) noexcept;

  /// The sim thread is about to write what a search running ahead may read: those searches finish first.
  inline void PATH_AheadBarrier(
    const EPathAheadWrite cause
  ) noexcept
  {
    if (gPathAheadActive.load(std::memory_order_relaxed)) {
      PATH_AheadBarrierSlow(cause);
    }
  }
} // namespace moho
