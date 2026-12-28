// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

namespace moho
{
  class CUnitUpdateFills;
  class Sim;
  struct SSyncData;

  /// Added in our engine implementation (64-bit): with `sim_ParallelSyncWalk` and `sim_DirtyEntityOrder`, one job does
  /// the units' sync blocks and their part of the walk, and the records are written into counted places by the next.
  extern bool sim_SyncWalkChunks;
  /// Added in our engine implementation: compares each such packet, record by record, with the dirty list.
  extern bool sim_SyncWalkCheck;

#if SCFA_ARCH_64BIT
  /**
   * The sync walk in three steps, all of one packet and only on the sim thread. `PrepareSyncChunks` has the workers do
   * everything each unit's and hidden blip's `Sync` does to itself, a range of `Sim::mDirtyOrder` per job; false when
   * the walk has to run entity by entity (nothing was done).
   */
  [[nodiscard]] bool PrepareSyncChunks(Sim& sim);

  /// Gives every record its place, in list order, and syncs the entities left over; `fills.Finish` then writes the
  /// records. Returns how many entities the walk visited.
  [[nodiscard]] std::int32_t PlaceSyncChunks(SSyncData& syncData, CUnitUpdateFills& fills);

  /// After `fills.Finish`: the check modes' part.
  void FinishSyncChunks(const SSyncData& syncData);

  /// sim_SyncWalkCheck: logs when `Sim::mDirtyOrder` does not hold the dirty list's entities in its order.
  void CheckDirtyOrder(const Sim& sim, const char* where);
#endif
} // namespace moho
