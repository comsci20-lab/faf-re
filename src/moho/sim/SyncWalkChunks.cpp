// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/SyncWalkChunks.h"

#include <array>
#include <atomic>
#include <cstring>
#include <memory>
#include <span>
#include <vector>

#include "moho/console/CConCommand.h"
#include "moho/sim/ReconBlip.h"
#include "moho/sim/Sim.h"
#include "moho/sim/SimDriver.h"
#include "moho/sim/SimWorkerPool.h"
#include "moho/sim/UnitUpdateFill.h"
#include "moho/unit/core/Unit.h"
#include "scfa/core/utils/Logging.h"

namespace moho
{
  bool sim_DirtyEntityOrder = true;
  TConVar<bool> gTConVar_sim_DirtyEntityOrder(
    "sim_DirtyEntityOrder",
    "The coordinate pass and the sync walk take the changed entities from an array kept beside their list, not link by "
    "link (64-bit; same order, same sim, same packet).",
    &sim_DirtyEntityOrder
  );

  bool sim_SyncWalkChunks = true;
  TConVar<bool> gTConVar_sim_SyncWalkChunks(
    "sim_SyncWalkChunks",
    "With sim_ParallelSyncWalk and sim_DirtyEntityOrder, one job on the sim workers refreshes the units' sync blocks "
    "and "
    "does their part of the walk, the sim thread only counts the records' places, and the workers write them, short "
    "ones too (64-bit; same packet).",
    &sim_SyncWalkChunks
  );

  bool sim_SyncWalkCheck = false;
  TConVar<bool> gTConVar_sim_SyncWalkCheck(
    "sim_SyncWalkCheck",
    "Check mode for sim_DirtyEntityOrder and sim_SyncWalkChunks: each packet's records are compared with the dirty "
    "list "
    "and the entities, and a difference is logged as SYNCWALK-CHECK.",
    &sim_SyncWalkCheck
  );

  bool sim_SkipUnreadSync = true;
  TConVar<bool> gTConVar_sim_SkipUnreadSync(
    "sim_SkipUnreadSync",
    "Headless only, when nothing it was asked for reads them: a beat's packet gets no unit, entity and order records, "
    "and nothing works out who sees which decal (64-bit; same sim).",
    &sim_SkipUnreadSync
  );

  namespace
  {
    std::atomic<bool> sSyncRecordsRead{true};
  }

  void SYNC_SetRecordsRead(
    const bool read
  ) noexcept
  {
    sSyncRecordsRead.store(read, std::memory_order_relaxed);
  }

  bool SYNC_RecordsRead() noexcept
  {
    return sSyncRecordsRead.load(std::memory_order_relaxed);
  }

#if SCFA_ARCH_64BIT // sim_SyncWalkChunks
  std::int32_t SettleDirtyEntities(
    Sim& sim
  )
  {
    constexpr std::size_t kAhead = 8u;
    const std::span<Entity* const> entities = sim.mDirtyOrder.Entries(); // leaving only empties an entity's place
    std::int32_t visited = 0;
    for (std::size_t index = 0; index < entities.size(); ++index) {
      if (index + kAhead < entities.size() && entities[index + kAhead] != nullptr) {
        __builtin_prefetch(&entities[index + kAhead]->mQueueRelinkBlocked);
      }
      if (Entity* const entity = entities[index]; entity != nullptr) {
        entity->SettleUnsynced();
        ++visited;
      }
    }
    return visited;
  }

  namespace
  {
    constexpr std::size_t kGrain = 64u;
    constexpr std::size_t kMinEntities = 256u;

    enum ELane : std::size_t
    {
      LANE_UnitShort,
      LANE_EntityShort,
      LANE_UnitWhole,
      LANE_EntityWhole,
      LANE_Count
    };
    using SLaneCounts = std::array<std::uint32_t, LANE_Count>;

    /**
     * The records of one unit whose `Sync` touched nothing but itself.
     */
    struct SRecord
    {
      const SSTIUnitVariableData* mUnitData;
      const SSTIEntityVariableData* mEntityData;
      EntId mEntityId;
      std::uint8_t mRequestRefreshUI;
      bool mUnitShort;
      bool mEntityShort;
    };

    /**
     * A run of records with no other entity's in between, and the entity to sync after it (null: the chunk ends).
     */
    struct SStretch
    {
      Entity* mNext;
      std::uint32_t mRecords;
      bool mPlaced;
      SLaneCounts mCounts;
      SLaneCounts mPlaces;
    };

    struct alignas(
      64
    ) SChunk
    {
      std::uint32_t mEntities;
      std::uint32_t mStretches;
      SLaneCounts mCounts; // records of its stretches, and room for one of each kind per entity synced after one
    };

    /**
     * Kept from packet to packet: the records of chunk c start at c * kGrain, its stretches at c * (kGrain + 1).
     */
    std::vector<SRecord> sRecords;
    std::vector<SStretch> sStretches;
    std::vector<SChunk> sChunks;
    std::size_t sChunkCount = 0;

    void PrepareChunk(
      const std::span<Entity* const> entities,
      const std::size_t begin,
      const std::size_t end
    )
    {
      constexpr std::size_t kAhead = 4u;
      const std::size_t chunkIndex = begin / kGrain;
      SChunk& chunk = sChunks[chunkIndex];
      SRecord* record = &sRecords[begin];
      SStretch* const stretches = &sStretches[chunkIndex * (kGrain + 1u)];
      const bool unitDelta = SyncUnitDeltaForPacket();
      const bool entityDelta = SyncEntityDeltaForPacket();

      chunk = SChunk{};
      stretches[0] = SStretch{};
      for (std::size_t index = begin; index < end; ++index) {
        if (index + kAhead < end && entities[index + kAhead] != nullptr) {
          __builtin_prefetch(entities[index + kAhead]);
        }
        Entity* const entity = entities[index];
        if (entity == nullptr) {
          continue;
        }
        ++chunk.mEntities;
        SSyncWalkResult result;
        Unit* const unit = entity->IsUnit();
        if (unit != nullptr) {
          unit->RefreshSyncBlock();
          unit->PrepareSyncWalk(result);
        } else if (ReconBlip* const blip = entity->IsReconBlip(); blip != nullptr) {
          blip->PrepareSyncWalk(result);
        }
        if (result.mKind == SSyncWalkResult::EKind::Nothing) {
          continue;
        }
        SStretch& stretch = stretches[chunk.mStretches];
        if (result.mKind == SSyncWalkResult::EKind::Serial) {
          stretch.mNext = entity;
          for (std::uint32_t& count : chunk.mCounts) {
            ++count;
          }
          stretches[++chunk.mStretches] = SStretch{};
          continue;
        }
        if (!result.mUnitHot && unitDelta) {
          unit->mSyncColdSent = 1u;
        }
        if (!result.mEntityHot && entityDelta) {
          entity->mEntityColdSent = 1u;
        }
        *record++ = SRecord{
          result.mUnitData,
          result.mEntityData,
          result.mEntityId,
          result.mRequestRefreshUI,
          result.mUnitHot,
          result.mEntityHot
        };
        const std::size_t unitLane = result.mUnitHot ? LANE_UnitShort : LANE_UnitWhole;
        const std::size_t entityLane = result.mEntityHot ? LANE_EntityShort : LANE_EntityWhole;
        ++stretch.mRecords;
        ++stretch.mCounts[unitLane];
        ++stretch.mCounts[entityLane];
        ++chunk.mCounts[unitLane];
        ++chunk.mCounts[entityLane];
      }
      ++chunk.mStretches;
    }

    void FillChunk(
      SSyncData& syncData,
      const std::size_t chunkIndex
    )
    {
      const SRecord* record = &sRecords[chunkIndex * kGrain];
      const SStretch* const stretches = &sStretches[chunkIndex * (kGrain + 1u)];
      for (std::uint32_t s = 0; s < sChunks[chunkIndex].mStretches; ++s) {
        const SStretch& stretch = stretches[s];
        if (!stretch.mPlaced) {
          return; // the walk threw before it got here
        }
        SLaneCounts place = stretch.mPlaces;
        for (const SRecord* const end = record + stretch.mRecords; record != end; ++record) {
          if (record->mUnitShort) {
            SUnitHotUpdateEntry* const entry = std::construct_at(&syncData.mUnitHotUpdates[place[LANE_UnitShort]++]);
            entry->mEntityId = record->mEntityId;
            entry->mReconFlags = 28;
            entry->mData.CaptureFrom(*record->mUnitData);
          } else {
            SUnitVariableUpdateEntry* const entry = std::construct_at(
              &syncData.mUnitUpdates[place[LANE_UnitWhole]++], record->mEntityId, SSTIUnitVariableData::SUnfilled{}
            );
            entry->mReconFlags = 28;
            entry->mVariableData.AssignHeapMembersFrom(*record->mUnitData);
            entry->mVariableData.AssignInlineMembersFrom(*record->mUnitData);
          }
          if (record->mEntityShort) {
            SEntityHotUpdateEntry* const entry =
              std::construct_at(&syncData.mEntityHotUpdates[place[LANE_EntityShort]++]);
            entry->mEntityId = record->mEntityId;
            entry->mData.CaptureFrom(*record->mEntityData);
            entry->mData.mRequestRefreshUI = record->mRequestRefreshUI;
          } else {
            SEntityVariableUpdateEntry* const entry = std::construct_at(
              &syncData.mEntityUpdates[place[LANE_EntityWhole]++],
              record->mEntityId,
              SSTIEntityVariableData::SUnfilled{}
            );
            entry->mVariableData = *record->mEntityData;
            entry->mVariableData.mRequestRefreshUI = record->mRequestRefreshUI;
          }
        }
      }
    }

    template <class TRecord>
    void ReserveMore(
      fa::vector<TRecord>& records,
      const std::size_t count
    )
    {
      records.reserve(records.size() + count);
    }

    /**
     * sim_SyncWalkCheck: what an entity of the dirty list was before the walk.
     */
    struct SExpected
    {
      Entity* mEntity;
      Unit* mUnit;
      std::uint8_t mRequestRefreshUI;
      bool mUnitMayBeShort;
      bool mEntityMayBeShort;
    };
    const Sim* sCheckedSim = nullptr; // set while the packet of this sim is checked
    std::vector<SExpected> sExpected;
    std::uint64_t sCheckedPackets = 0;
    std::uint64_t sCheckedRecords = 0;
    std::uint64_t sCheckedShort = 0;
    std::uint64_t sDifferences = 0;

    void ReportDifference(
      const char* const what,
      const EntId entityId
    )
    {
      if (++sDifferences <= 100u) {
        scfa::Warnf("SYNCWALK-CHECK: %s (entity 0x%08x)", what, static_cast<unsigned>(entityId));
      }
    }

    void NoteExpected(
      const Sim& sim
    )
    {
      sCheckedSim = &sim;
      sExpected.clear();
      for (Entity* const entity : const_cast<Sim&>(sim).mCoordEntities.owners()) {
        Unit* const unit = entity->IsUnit();
        sExpected.push_back(
          SExpected{
            entity,
            unit,
            entity->mVarDat.mRequestRefreshUI,
            unit != nullptr && unit->mSyncColdSent != 0u && !unit->NeedSyncGameData,
            entity->mEntityColdSent != 0u
          }
        );
      }
    }

    /**
     * The first difference between a unit's short record and one made from the unit now.
     */
    [[nodiscard]] const char* ShortUnitDifference(
      const SSTIUnitHotData& sent,
      const SSTIUnitVariableData& data
    )
    {
      SSTIUnitHotData now{};
      now.CaptureFrom(data);
      constexpr std::size_t kPlainBytes = offsetof(SSTIUnitHotData, mOverchargePaused) + sizeof(bool);
      if (std::memcmp(static_cast<const void*>(&sent), static_cast<const void*>(&now), kPlainBytes) != 0) {
        return "a unit's changing members differ";
      }
      if (sent.mSharedPose != now.mSharedPose || sent.mPriorSharedPose != now.mPriorSharedPose) {
        return "a unit's pose handles differ";
      }
      return nullptr;
    }

    [[nodiscard]] const char* ShortEntityDifference(
      const SSTIEntityHotData& sent,
      const SSTIEntityVariableData& data,
      const std::uint8_t requestRefreshUI
    )
    {
      SSTIEntityHotData now{};
      now.CaptureFrom(data);
      now.mRequestRefreshUI = requestRefreshUI;
      constexpr std::size_t kBytes = offsetof(SSTIEntityHotData, mUsingAltFootprintSecondary) + sizeof(std::uint8_t);
      return std::memcmp(static_cast<const void*>(&sent), static_cast<const void*>(&now), kBytes) != 0
        ? "an entity's changing members differ"
        : nullptr;
    }

    /**
     * Walks the packet's four lanes with the dirty list as it was before the walk.
     */
    void CheckPacket(
      const SSyncData& syncData
    )
    {
      std::array<std::size_t, LANE_Count> at{};
      const auto next = [&at](const auto& records, const ELane lane, const EntId id) {
        return at[lane] < records.size() && records[at[lane]].mEntityId == id ? &records[at[lane]++] : nullptr;
      };
      for (const SExpected& expected : sExpected) {
        const Entity& entity = *expected.mEntity;
        const EntId id = entity.id_;
        const auto* const unitShort = next(syncData.mUnitHotUpdates, LANE_UnitShort, id);
        const auto* const unitWhole = next(syncData.mUnitUpdates, LANE_UnitWhole, id);
        const auto* const entityShort = next(syncData.mEntityHotUpdates, LANE_EntityShort, id);
        const auto* const entityWhole = next(syncData.mEntityUpdates, LANE_EntityWhole, id);
        const bool blip = const_cast<Entity&>(entity).IsReconBlip() != nullptr;
        // A prop is published whatever its visibility, and its request is not cleared.
        const bool prop = const_cast<Entity&>(entity).IsProp() != nullptr;
        const bool published = entity.mOnDestroyDispatched == 0u && (prop || entity.mVarDat.mVisibilityHidden != 0u);
        const int unitRecords = (unitShort != nullptr) + (unitWhole != nullptr);
        const int entityRecords = (entityShort != nullptr) + (entityWhole != nullptr);
        sCheckedRecords += static_cast<std::uint64_t>(unitRecords + entityRecords);
        sCheckedShort += static_cast<std::uint64_t>((unitShort != nullptr) + (entityShort != nullptr));
        if (
          entityRecords != (published ? 1 : 0) ||
          unitRecords != (published && (blip || expected.mUnit != nullptr) ? 1 : 0)
        ) {
          ReportDifference("records missing, too many or out of order", id);
          return; // every later one would be reported as well
        }
        if (!prop && entity.mVarDat.mRequestRefreshUI != 0u) {
          ReportDifference("the refresh request was not cleared", id);
        }
        if (!published || expected.mUnit == nullptr) {
          continue; // written by the entity's own Sync
        }
        const SSTIUnitVariableData& unitData = expected.mUnit->VarDat();
        const char* difference = nullptr;
        if ((unitShort != nullptr) != (expected.mUnitMayBeShort && !unitData.mDidRefresh && SyncUnitDeltaForPacket())) {
          difference = "a unit record is short or whole when it should not be";
        } else if (unitShort != nullptr) {
          difference = unitShort->mReconFlags != 28 ? "recon flags" : ShortUnitDifference(unitShort->mData, unitData);
        } else {
          SSTIUnitHotData sent{};
          sent.CaptureFrom(unitWhole->mVariableData);
          difference = unitWhole->mReconFlags != 28 ? "recon flags" : ShortUnitDifference(sent, unitData);
          if (difference == nullptr) {
            difference = UnitColdDifference(unitWhole->mVariableData, unitData);
          }
          if (difference == nullptr && unitWhole->mVariableData.mDidRefresh != unitData.mDidRefresh) {
            difference = "mDidRefresh";
          }
        }
        if (difference != nullptr) {
          ReportDifference(difference, id);
        }
        if (entityShort != nullptr) {
          difference = !expected.mEntityMayBeShort
            ? "an entity record is short when it should not be"
            : ShortEntityDifference(entityShort->mData, entity.mVarDat, expected.mRequestRefreshUI);
        } else {
          SSTIEntityHotData sent{};
          sent.CaptureFrom(entityWhole->mVariableData);
          difference = ShortEntityDifference(sent, entity.mVarDat, expected.mRequestRefreshUI);
          if (difference == nullptr) {
            difference = EntityColdDifference(entityWhole->mVariableData, entity.mVarDat);
          }
        }
        if (difference != nullptr) {
          ReportDifference(difference, id);
        }
      }
      if (
        at[LANE_UnitShort] != syncData.mUnitHotUpdates.size() || at[LANE_UnitWhole] != syncData.mUnitUpdates.size() ||
        at[LANE_EntityShort] != syncData.mEntityHotUpdates.size() ||
        at[LANE_EntityWhole] != syncData.mEntityUpdates.size()
      ) {
        ReportDifference("records of no entity in the dirty list", 0);
      }
    }
  } // namespace

  void CheckDirtyOrder(
    const Sim& sim,
    const char* const where
  )
  {
    const std::span<Entity* const> entries = sim.mDirtyOrder.Entries();
    std::size_t index = 0;
    std::size_t count = 0;
    for (const Entity* const entity : const_cast<Sim&>(sim).mCoordEntities.owners()) {
      while (index < entries.size() && entries[index] == nullptr) {
        ++index;
      }
      if (index == entries.size() || entries[index] != entity || entity->mDirtyPlace != index + 1u) {
        ReportDifference(where, entity->id_);
        return;
      }
      ++index;
      ++count;
    }
    if (count != sim.mDirtyOrder.Count()) {
      ReportDifference(where, 0);
    }
  }

  bool PrepareSyncChunks(
    Sim& sim
  )
  {
    const std::span<Entity* const> entities = sim.mDirtyOrder.Entries();
    if (
      !sim_SyncWalkChunks || !sim_DirtyEntityOrder || !sim_ParallelSyncWalk || !sim_ParallelUnitSyncRefresh ||
      !sim_ParallelSyncHeap || !sim_ParallelEntitySync || entities.size() < kMinEntities
    ) {
      return false;
    }
    sCheckedSim = nullptr;
    if (sim_SyncWalkCheck) {
      CheckDirtyOrder(sim, "the array differs from the list before the sync");
      NoteExpected(sim);
    }
    sChunkCount = (entities.size() + kGrain - 1u) / kGrain;
    if (sChunks.size() < sChunkCount) {
      const std::size_t room = sChunkCount + sChunkCount / 4u;
      sChunks.resize(room);
      sRecords.resize(room * kGrain);
      sStretches.resize(room * (kGrain + 1u));
    }
    CSimWorkerPool::Get().ParallelFor(
      entities.size(), kGrain, [entities](const std::size_t begin, const std::size_t end) {
      PrepareChunk(entities, begin, end);
    }
    );
    return true;
  }

  std::int32_t PlaceSyncChunks(
    SSyncData& syncData,
    CUnitUpdateFills& fills
  )
  {
    // Room for every record first: a lane must not move while it has places nobody has written yet.
    std::array<std::size_t, LANE_Count> room{};
    std::size_t entities = 0;
    for (std::size_t c = 0; c < sChunkCount; ++c) {
      entities += sChunks[c].mEntities;
      for (std::size_t lane = 0; lane < LANE_Count; ++lane) {
        room[lane] += sChunks[c].mCounts[lane];
      }
    }
    ReserveMore(syncData.mUnitHotUpdates, room[LANE_UnitShort]);
    ReserveMore(syncData.mEntityHotUpdates, room[LANE_EntityShort]);
    ReserveMore(syncData.mUnitUpdates, room[LANE_UnitWhole]);
    ReserveMore(syncData.mEntityUpdates, room[LANE_EntityWhole]);

    fills.AddChunks(sChunkCount, &FillChunk);
    for (std::size_t c = 0; c < sChunkCount; ++c) {
      SStretch* const stretches = &sStretches[c * (kGrain + 1u)];
      for (std::uint32_t s = 0; s < sChunks[c].mStretches; ++s) {
        SStretch& stretch = stretches[s];
        const auto place = [&stretch](auto& records, const ELane lane) {
          stretch.mPlaces[lane] = static_cast<std::uint32_t>(records.append_unconstructed(stretch.mCounts[lane]));
        };
        place(syncData.mUnitHotUpdates, LANE_UnitShort);
        place(syncData.mEntityHotUpdates, LANE_EntityShort);
        place(syncData.mUnitUpdates, LANE_UnitWhole);
        place(syncData.mEntityUpdates, LANE_EntityWhole);
        stretch.mPlaced = true;
        if (stretch.mNext != nullptr) {
          stretch.mNext->Sync(&syncData);
        }
      }
    }
    return static_cast<std::int32_t>(entities);
  }

  void FinishSyncChunks(
    const SSyncData& syncData
  )
  {
    if (sim_SyncUnitDeltaCheck) {
      for (std::size_t c = 0; c < sChunkCount; ++c) {
        const SRecord* record = &sRecords[c * kGrain];
        for (std::uint32_t s = 0; s < sChunks[c].mStretches; ++s) {
          for (std::uint32_t r = 0; r < sStretches[c * (kGrain + 1u) + s].mRecords; ++r, ++record) {
            if (SyncUnitDeltaForPacket()) {
              CheckSyncUnitDelta(record->mEntityId, *record->mUnitData, !record->mUnitShort);
            }
            if (SyncEntityDeltaForPacket()) {
              CheckSyncEntityDelta(record->mEntityId, *record->mEntityData, !record->mEntityShort);
            }
          }
        }
      }
    }
    if (sCheckedSim != nullptr) {
      CheckPacket(syncData);
      CheckDirtyOrder(*sCheckedSim, "the array differs from the list after the sync");
      if (++sCheckedPackets % 500u == 0u) {
        scfa::Logf(
          "SYNCWALK-CHECK: %llu packets, %llu records (%llu short), %llu differences",
          static_cast<unsigned long long>(sCheckedPackets),
          static_cast<unsigned long long>(sCheckedRecords),
          static_cast<unsigned long long>(sCheckedShort),
          static_cast<unsigned long long>(sDifferences)
        );
      }
      sCheckedSim = nullptr;
    }
  }
#endif
} // namespace moho
