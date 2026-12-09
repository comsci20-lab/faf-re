// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include <cstddef>
#include <cstdint>

#include <memory>

namespace moho
{
  using EntId = std::int32_t;

  class CAniPose;
  struct SPerArmyReconInfo;
  struct SSTIEntityVariableData;
  struct SSTIUnitVariableData;
  struct SSyncData;
  struct SEntityVariableUpdateEntry;
  struct SUnitVariableUpdateEntry;

  /// Engine additions: `sim_ParallelSyncHeap` (unit records' allocating copy half on the fill
  /// workers too) and `sim_ParallelEntitySync` (entity records' copy on the fill workers). Both
  /// only act while `sim_ParallelSync` defers unit records. The packet only goes to the client:
  /// the allocations land on worker threads (the engine allocator is thread-safe) and in a
  /// different order, and every byte the client reads is the serial one.
  extern bool sim_SyncInPlace;
  extern bool sim_SyncBuildOnce;
  extern bool sim_ParallelSyncHeap;
  extern bool sim_ParallelEntitySync;
  extern bool sim_ParallelSyncWalk;

  /// Engine addition (sim_SyncUnitDelta, 64-bit): whether the packet `Sim::Sync` is building may carry short unit
  /// records. Set once per packet on the sim thread, before the walk.
  void SetSyncUnitDeltaForPacket(bool allowed) noexcept;
  [[nodiscard]] bool SyncUnitDeltaForPacket() noexcept;
  /// sim_SyncUnitDeltaCheck: remember a unit's whole record (`whole`), or compare a short one against it.
  void CheckSyncUnitDelta(EntId entityId, const SSTIUnitVariableData& data, bool whole);
  /// Appends `entityId`'s short record, from `data`.
  void QueueUnitHotUpdate(SSyncData* syncData, EntId entityId, const SSTIUnitVariableData& data);

  /// Engine addition (sim_SyncEntityDelta, 64-bit): an entity whose mesh, underlay, sounds and intel attributes
  /// are unchanged since its last whole record, and that has no attachment ids, sends a short entity record.
  extern bool sim_SyncEntityDelta;
  void SetSyncEntityDeltaForPacket(bool allowed) noexcept;
  [[nodiscard]] bool SyncEntityDeltaForPacket() noexcept;
  /// sim_SyncUnitDeltaCheck: remember an entity's whole record (`whole`), or compare a short one against it.
  void CheckSyncEntityDelta(EntId entityId, const SSTIEntityVariableData& data, bool whole);
  /// Appends `entityId`'s short entity record, from `data`, with `requestRefreshUI` (taken before Sync clears it).
  void QueueEntityHotUpdate(
    SSyncData* syncData,
    EntId entityId,
    const SSTIEntityVariableData& data,
    std::uint8_t requestRefreshUI
  );

  /// Engine addition (`sim_ParallelSyncWalk`): what a worker found out about one entity of the sync walk.
  struct SSyncWalkResult
  {
    enum class EKind : std::uint8_t
    {
      Serial,  // the sim thread calls `Entity::Sync`
      Nothing, // `Entity::Sync` would publish nothing; its other effects are done
      Records, // `Entity::Sync` would publish the two records below; its other effects are done
    };
    EKind mKind = EKind::Serial;
    std::uint8_t mRequestRefreshUI = 0;
    bool mUnitHot = false;   // sim_SyncUnitDelta: the unit's record is a short one
    bool mEntityHot = false; // sim_SyncEntityDelta: with mUnitHot, its entity record is a short one too
    EntId mEntityId = 0;
    const SSTIUnitVariableData* mUnitData = nullptr;
    const SSTIEntityVariableData* mEntityData = nullptr;
  };

  /// Appends the two records of a `Records` result, their copies left to `CUnitUpdateFills::Finish`. False
  /// when records are not being deferred (nothing was appended). The caller reserved room for every record of the walk,
  /// as a vector holding a record that isn't constructed yet must not grow.
  [[nodiscard]] bool QueueSyncWalkRecords(SSyncData* syncData, const SSyncWalkResult& result);
  /// sim_SyncUnitDelta: only the entity record of a `Records` result (its unit record went out short).
  [[nodiscard]] bool QueueSyncWalkEntityRecord(SSyncData* syncData, const SSyncWalkResult& result);

  /**
   * Engine addition, not in the binary: what `ReconBlip::SyncInterface` writes over a unit-update
   * record after the payload copy. The two pose handles come from the focus army's recon snapshot;
   * the stun ticks only when the blip's creator is alive.
   */
  struct SUnitUpdateOverrides
  {
    const std::shared_ptr<CAniPose>* mPriorPose = nullptr; // with mPose: replace both handles
    const std::shared_ptr<CAniPose>* mPose = nullptr;
    bool mHasStunTicks = false;
    std::int32_t mStunTicks = 0;
  };

  /**
   * Engine addition, not in the binary: the unit-update payload copies of `Sim::Sync` on
   * CSimWorkerPool. Switch: `sim_ParallelSync`, active only while `sim_Workers > 0`.
   *
   * `QueueUnitVariableUpdate` appends one record per synced unit or blip and copies the whole
   * `SSTIUnitVariableData` into it. While a `CUnitUpdateFills` is active for a packet:
   * - the sim thread still appends every record in walk order, and copies the members that may
   *   allocate (`SSTIUnitVariableData::AssignHeapMembersFrom`), so the packet allocates exactly
   *   what, and in the order, the serial walk allocates;
   * - the rest of each copy (`AssignInlineMembersFrom`, then any `SUnitUpdateOverrides`) is
   *   recorded and done by `Finish`, on workers. That half never allocates or frees: the record's
   *   pose handles start empty, so copying them only retains, and an override releases a handle
   *   the source still holds.
   *
   * Each fill writes only its own record. It reads a payload that nothing writes between the
   * append and `Finish`: a unit's `Sync` writes only its own payload, before appending it.
   * The packet is not checksummed, but the client reads it, so it must be byte-identical to the
   * serial one, and it is: the same fields get the same values, only later.
   */
  class CUnitUpdateFills
  {
  public:
    /// Becomes the active fill list for `syncData` when the phase is enabled; otherwise does nothing.
    explicit CUnitUpdateFills(SSyncData* syncData);

    /// Finishes any fills still pending, serially (the walk threw).
    ~CUnitUpdateFills();

    CUnitUpdateFills(const CUnitUpdateFills&) = delete;
    CUnitUpdateFills& operator=(const CUnitUpdateFills&) = delete;

    /// Completes every deferred record (on workers) and deactivates. Call once the walk is done.
    void Finish();

  private:
    void FillRange(std::size_t begin, std::size_t end) const;
    void FillEntityRange(std::size_t begin, std::size_t end) const;

    SSyncData* mSyncData = nullptr;
  };

  /**
   * Engine addition, not in the binary: appends `entityId`'s record the way
   * `QueueUnitVariableUpdate` does, leaving the allocation-free half of the copy, and the
   * `overrides`, to `CUnitUpdateFills::Finish`. Returns the record, or nullptr when no fill list
   * is active for `syncData` (or it is full); the caller then takes the serial path.
   */
  [[nodiscard]] SUnitVariableUpdateEntry* QueueUnitVariableUpdateDeferred(
    SSyncData* syncData,
    EntId entityId,
    const SSTIUnitVariableData& variableData,
    const SUnitUpdateOverrides& overrides = {}
  );

  /**
   * Engine addition (`sim_ParallelEntitySync`): appends `entityId`'s entity-update record the way
   * `QueueEntityVariableUpdate` does and leaves the payload copy to `CUnitUpdateFills::Finish`.
   * Returns nullptr when entity records are not being deferred; the caller then queues serially.
   * The copy takes `variableData` as it is at `Finish`, except `mRequestRefreshUI`, which is
   * taken now (`Entity::Sync` clears it right after queueing).
   */
  [[nodiscard]] SEntityVariableUpdateEntry*
  QueueEntityVariableUpdateDeferred(SSyncData* syncData, EntId entityId, const SSTIEntityVariableData& variableData);

  /**
   * Captures scroll endpoints into the newest queued entity record. When that
   * record is deferred, preserves these captured values across its later copy.
   * Caller must establish current visibility before passing live creator data.
   * Does not retain source pointers or modify any simulation entity payload.
   */
  void OverrideEntityUpdateScroll(SSyncData* syncData, const SSTIEntityVariableData& source);

  /**
   * Engine addition (`sim_ParallelEntitySync`): when the newest entity-update record of
   * `syncData` was deferred, has `Finish` overwrite its mesh, health, completion and dead lanes
   * from `reconInfo` after the copy (what `ReconBlip::SyncInterface` writes) and returns true.
   */
  [[nodiscard]] bool OverrideDeferredEntityUpdateFromRecon(SSyncData* syncData, const SPerArmyReconInfo* reconInfo);
} // namespace moho
