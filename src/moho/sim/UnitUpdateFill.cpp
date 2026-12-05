#include "moho/sim/UnitUpdateFill.h"

#include "moho/animation/CAniPose.h"
#include "moho/console/CConCommand.h"
#include "moho/sim/ReconBlip.h"
#include "moho/sim/SimDriver.h"
#include "moho/sim/SimWorkerPool.h"
#include "moho/unit/core/Unit.h"

namespace moho
{
  bool sim_SyncFillsOneDispatch = true;
  TConVar<bool> gTConVar_sim_SyncFillsOneDispatch(
    "sim_SyncFillsOneDispatch",
    "With sim_ParallelSync, unit-update and entity-update record copies go to the workers in one "
    "dispatch instead of one after the other (same packet).",
    &sim_SyncFillsOneDispatch
  );

  namespace
  {
    /// One deferred record: where it is, and what completes it.
    struct SUnitUpdateFill
    {
      std::size_t mIndex;                  // into SSyncData::mUnitUpdates
      const SSTIUnitVariableData* mSource; // the payload passed to the queue call
      SUnitUpdateOverrides mOverrides;
      bool mHeapDeferred; // sim_ParallelSyncHeap: the allocating half too
      bool mConstruct = false; // sim_ParallelSyncWalk: the record itself too, for entity mEntityId
      EntId mEntityId = 0;
    };

    // Static, so recording a fill never allocates (that would shift the sim heap). A packet with
    // more records than this sends the rest down the serial path.
    constexpr std::size_t kMaxUnitUpdateFills = 1u << 16;
    SUnitUpdateFill sUnitUpdateFills[kMaxUnitUpdateFills];
    std::size_t sUnitUpdateFillCount = 0;
    const CUnitUpdateFills* sActiveUnitUpdateFills = nullptr;

    /// One deferred entity-update record (sim_ParallelEntitySync).
    struct SEntityUpdateFill
    {
      std::size_t mIndex;                    // into SSyncData::mEntityUpdates
      const SSTIEntityVariableData* mSource; // the payload passed to the queue call
      std::uint8_t mRequestRefreshUI;        // the source's value when queued
      bool mHasScrollOverride;               // endpoints captured in the queued record
      const SPerArmyReconInfo* mReconOverrides;
      bool mConstruct = false; // sim_ParallelSyncWalk: the record itself too, for entity mEntityId
      EntId mEntityId = 0;
    };
    SEntityUpdateFill sEntityUpdateFills[kMaxUnitUpdateFills];
    std::size_t sEntityUpdateFillCount = 0;
    SSyncData* sActiveSyncData = nullptr;

    // Records per worker chunk. Fills are independent, so this only sets the dispatch overhead;
    // it never depends on the worker count.
    constexpr std::size_t kUnitUpdateFillGrain = 128;
  } // namespace

  CUnitUpdateFills::CUnitUpdateFills(
    SSyncData* const syncData
  )
  {
    if (
      syncData == nullptr || sActiveUnitUpdateFills != nullptr || !sim_ParallelSync ||
      !CSimWorkerPool::ParallelEnabled()
    ) {
      return;
    }
    mSyncData = syncData;
    sActiveUnitUpdateFills = this;
    sActiveSyncData = syncData;
    sUnitUpdateFillCount = 0;
    sEntityUpdateFillCount = 0;
  }

  CUnitUpdateFills::~CUnitUpdateFills()
  {
    if (mSyncData == nullptr) {
      return;
    }
    FillRange(0, sUnitUpdateFillCount);
    FillEntityRange(0, sEntityUpdateFillCount);
    sUnitUpdateFillCount = 0;
    sEntityUpdateFillCount = 0;
    sActiveUnitUpdateFills = nullptr;
    sActiveSyncData = nullptr;
  }

  void CUnitUpdateFills::Finish()
  {
    if (mSyncData == nullptr) {
      return;
    }
    // Stop deferring before the fills run: nothing may append while workers write records.
    sActiveUnitUpdateFills = nullptr;
    sActiveSyncData = nullptr;
    const std::size_t count = sUnitUpdateFillCount;
    const std::size_t entityCount = sEntityUpdateFillCount;
    if (sim_SyncFillsOneDispatch) {
      // Unit fills first, then entity fills, as one index range. They write different record
      // vectors and only read their sources, so a chunk may hold the end of one and the start of
      // the other.
      CSimWorkerPool::Get().ParallelFor(
        count + entityCount, kUnitUpdateFillGrain, [this, count](const std::size_t begin, const std::size_t end) {
        if (begin < count) {
          FillRange(begin, end < count ? end : count);
        }
        if (end > count) {
          FillEntityRange(begin > count ? begin - count : 0u, end - count);
        }
      }
      );
      sUnitUpdateFillCount = 0;
      sEntityUpdateFillCount = 0;
      mSyncData = nullptr;
      return;
    }
    CSimWorkerPool::Get().ParallelFor(
      count, kUnitUpdateFillGrain, [this](const std::size_t begin, const std::size_t end) {
      FillRange(begin, end);
    }
    );
    CSimWorkerPool::Get().ParallelFor(
      entityCount, kUnitUpdateFillGrain, [this](const std::size_t begin, const std::size_t end) {
      FillEntityRange(begin, end);
    }
    );
    sUnitUpdateFillCount = 0;
    sEntityUpdateFillCount = 0;
    mSyncData = nullptr;
  }

  void CUnitUpdateFills::FillRange(
    const std::size_t begin,
    const std::size_t end
  ) const
  {
    for (std::size_t i = begin; i < end; ++i) {
      const SUnitUpdateFill& fill = sUnitUpdateFills[i];
      if (fill.mConstruct) {
        SUnitVariableUpdateEntry* const entry =
          std::construct_at(&mSyncData->mUnitUpdates[fill.mIndex], fill.mEntityId, SSTIUnitVariableData::SUnfilled{});
        entry->mReconFlags = 28;
      }
      SSTIUnitVariableData& payload = mSyncData->mUnitUpdates[fill.mIndex].mVariableData;
      if (fill.mHeapDeferred) {
        payload.AssignHeapMembersFrom(*fill.mSource);
      }
      payload.AssignInlineMembersFrom(*fill.mSource);

      const SUnitUpdateOverrides& overrides = fill.mOverrides;
      if (overrides.mPose != nullptr) {
        payload.mSharedPose = *overrides.mPose;
        payload.mPriorSharedPose = *overrides.mPriorPose;
      }
      if (overrides.mHasStunTicks) {
        payload.mStunTicks = overrides.mStunTicks;
      }
    }
  }

  SUnitVariableUpdateEntry* QueueUnitVariableUpdateDeferred(
    SSyncData* const syncData,
    const EntId entityId,
    const SSTIUnitVariableData& variableData,
    const SUnitUpdateOverrides& overrides
  )
  {
    if (syncData == nullptr || syncData != sActiveSyncData || sUnitUpdateFillCount == kMaxUnitUpdateFills) {
      return nullptr;
    }

    // QueueUnitVariableUpdate inserts a copy of a default record; constructing it in place leaves
    // the same bytes and allocates the same nothing. Growth, when the reserve falls short,
    // reallocates and copies the records exactly as the insert would.
    SUnitVariableUpdateEntry& entry = sim_SyncBuildOnce
      ? syncData->mUnitUpdates.emplace_back(entityId, SSTIUnitVariableData::SUnfilled{})
      : syncData->mUnitUpdates.emplace_back();
    entry.mEntityId = entityId;
    const bool heapDeferred = sim_ParallelSyncHeap;
    if (!heapDeferred) {
      entry.mVariableData.AssignHeapMembersFrom(variableData);
    }

    sUnitUpdateFills[sUnitUpdateFillCount++] =
      SUnitUpdateFill{syncData->mUnitUpdates.size() - 1u, &variableData, overrides, heapDeferred};
    return &entry;
  }

  void CUnitUpdateFills::FillEntityRange(
    const std::size_t begin,
    const std::size_t end
  ) const
  {
    for (std::size_t i = begin; i < end; ++i) {
      const SEntityUpdateFill& fill = sEntityUpdateFills[i];
      if (fill.mConstruct) {
        std::construct_at(&mSyncData->mEntityUpdates[fill.mIndex], fill.mEntityId, SSTIEntityVariableData::SUnfilled{});
      }
      SSTIEntityVariableData& payload = mSyncData->mEntityUpdates[fill.mIndex].mVariableData;
      // Snapshot only initialized override values; ordinary deferred records do
      // not need their default scroll lanes read. Queue storage may have moved.
      if (fill.mHasScrollOverride) {
        const auto scrollStart = payload.mScrollBeatStart;
        const auto scrollEnd = payload.mScrollBeatEnd;
        payload = *fill.mSource;
        payload.mScrollBeatStart = scrollStart;
        payload.mScrollBeatEnd = scrollEnd;
      } else {
        payload = *fill.mSource;
      }
      payload.mRequestRefreshUI = fill.mRequestRefreshUI;
      if (const SPerArmyReconInfo* const recon = fill.mReconOverrides; recon != nullptr) {
        payload.mMeshBlueprint = recon->mStiMesh;
        payload.mScmResource = recon->mMesh;
        payload.mHealth = recon->mHealth;
        payload.mMaxHealth = recon->mMaxHealth;
        payload.mFractionComplete = recon->mFractionComplete;
        payload.mIsDead = recon->mMaybeDead;
      }
    }
  }

  SEntityVariableUpdateEntry* QueueEntityVariableUpdateDeferred(
    SSyncData* const syncData,
    const EntId entityId,
    const SSTIEntityVariableData& variableData
  )
  {
    if (
      !sim_ParallelEntitySync || syncData == nullptr || syncData != sActiveSyncData ||
      sEntityUpdateFillCount == kMaxUnitUpdateFills
    ) {
      return nullptr;
    }

    // QueueEntityVariableUpdate pushes a default record, then writes the id and assigns the payload;
    // the assignment is what Finish does.
    if (sim_SyncBuildOnce) {
      syncData->mEntityUpdates.emplace_back(entityId, SSTIEntityVariableData::SUnfilled{});
    } else {
      syncData->mEntityUpdates.push_back(SEntityVariableUpdateEntry{});
    }
    SEntityVariableUpdateEntry& entry = syncData->mEntityUpdates.back();
    entry.mEntityId = entityId;
    sEntityUpdateFills[sEntityUpdateFillCount++] = SEntityUpdateFill{
      syncData->mEntityUpdates.size() - 1u, &variableData, variableData.mRequestRefreshUI, false, nullptr
    };
    return &entry;
  }

  bool sim_ParallelSyncWalk = true;
  TConVar<bool> gTConVar_sim_ParallelSyncWalk(
    "sim_ParallelSyncWalk",
    "With sim_ParallelSync, what the sync walk does for each unit and hidden recon blip runs on sim workers (same "
    "packet).",
    &sim_ParallelSyncWalk
  );

  bool QueueSyncWalkRecords(
    SSyncData* const syncData,
    const SSyncWalkResult& result
  )
  {
    if (
      !sim_ParallelEntitySync || syncData == nullptr || syncData != sActiveSyncData ||
      sUnitUpdateFillCount == kMaxUnitUpdateFills || sEntityUpdateFillCount == kMaxUnitUpdateFills
    ) {
      return false;
    }
    if (
      sim_ParallelSyncHeap && syncData->mUnitUpdates.size() < syncData->mUnitUpdates.capacity() &&
      syncData->mEntityUpdates.size() < syncData->mEntityUpdates.capacity()
    ) {
      // Only the places: the workers construct the records (a record is 600 bytes of memory no cache holds).
      SUnitUpdateFill& unitFill = sUnitUpdateFills[sUnitUpdateFillCount++];
      unitFill = SUnitUpdateFill{
        syncData->mUnitUpdates.append_unconstructed(), result.mUnitData, {}, true, true, result.mEntityId
      };
      SEntityUpdateFill& entityFill = sEntityUpdateFills[sEntityUpdateFillCount++];
      entityFill = SEntityUpdateFill{
        syncData->mEntityUpdates.append_unconstructed(),
        result.mEntityData,
        result.mRequestRefreshUI,
        false,
        nullptr,
        true,
        result.mEntityId
      };
      return true;
    }
    SUnitVariableUpdateEntry* const entry =
      QueueUnitVariableUpdateDeferred(syncData, result.mEntityId, *result.mUnitData);
    if (entry == nullptr) {
      return false;
    }
    entry->mReconFlags = 28;
    if (sim_SyncBuildOnce) {
      syncData->mEntityUpdates.emplace_back(result.mEntityId, SSTIEntityVariableData::SUnfilled{});
    } else {
      syncData->mEntityUpdates.emplace_back().mEntityId = result.mEntityId;
    }
    sEntityUpdateFills[sEntityUpdateFillCount++] = SEntityUpdateFill{
      syncData->mEntityUpdates.size() - 1u, result.mEntityData, result.mRequestRefreshUI, false, nullptr
    };
    return true;
  }

  void OverrideEntityUpdateScroll(
    SSyncData* const syncData,
    const SSTIEntityVariableData& source
  )
  {
    if (syncData == nullptr || syncData->mEntityUpdates.empty()) {
      return;
    }
    SSTIEntityVariableData& payload = syncData->mEntityUpdates.back().mVariableData;
    payload.mScrollBeatStart = source.mScrollBeatStart;
    payload.mScrollBeatEnd = source.mScrollBeatEnd;
    if (syncData == sActiveSyncData && sEntityUpdateFillCount != 0u) {
      SEntityUpdateFill& last = sEntityUpdateFills[sEntityUpdateFillCount - 1u];
      if (last.mIndex + 1u == syncData->mEntityUpdates.size()) {
        last.mHasScrollOverride = true;
      }
    }
  }

  bool OverrideDeferredEntityUpdateFromRecon(
    SSyncData* const syncData,
    const SPerArmyReconInfo* const reconInfo
  )
  {
    if (syncData == nullptr || syncData != sActiveSyncData || sEntityUpdateFillCount == 0u) {
      return false;
    }
    SEntityUpdateFill& last = sEntityUpdateFills[sEntityUpdateFillCount - 1u];
    if (last.mIndex + 1u != syncData->mEntityUpdates.size()) {
      return false; // the newest record was queued serially
    }
    last.mReconOverrides = reconInfo;
    return true;
  }

  bool sim_SyncBuildOnce = true;
  TConVar<bool> gTConVar_sim_SyncBuildOnce(
    "sim_SyncBuildOnce",
    "Unit and entity records of a sync packet are written once, not as defaults first (same packet).",
    &sim_SyncBuildOnce
  );

  bool sim_SyncInPlace = true;
  TConVar<bool> gTConVar_sim_SyncInPlace(
    "sim_SyncInPlace",
    "The serial unit-update queue builds each record in place, not from a default copy (same packet).",
    &sim_SyncInPlace
  );

  bool sim_ParallelSyncHeap = true;
  TConVar<bool> gTConVar_sim_ParallelSyncHeap(
    "sim_ParallelSyncHeap",
    "With sim_ParallelSync, copy the allocating members of unit-update records on workers too (same packet).",
    &sim_ParallelSyncHeap
  );

  bool sim_ParallelEntitySync = true;
  TConVar<bool> gTConVar_sim_ParallelEntitySync(
    "sim_ParallelEntitySync",
    "With sim_ParallelSync, copy entity-update records on workers (same packet).",
    &sim_ParallelEntitySync
  );
} // namespace moho
