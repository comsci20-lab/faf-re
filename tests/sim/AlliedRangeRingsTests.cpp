// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Tests allied intel sync overrides (Sim -> SSyncData).
#include <cstdint>

#include <gtest/gtest.h>

#include "moho/entity/EntityAttributes.h"
#include "moho/entity/SSTIEntityVariableData.h"
#include "moho/sim/IArmy.h"
#include "moho/sim/ReconBlip.h"
#include "moho/sim/SimDriver.h"
#include "moho/sim/SimWorkerPool.h"
#include "moho/sim/UnitUpdateFill.h"
#include "moho/unit/core/Unit.h"

namespace
{
  using namespace moho;

  struct ScopedSimSyncGlobals
  {
    int prevWorkers = sim_Workers;
    bool prevParallelSync = sim_ParallelSync;
    bool prevParallelEntitySync = sim_ParallelEntitySync;
    bool prevParallelHeap = sim_ParallelSyncHeap;

    ScopedSimSyncGlobals(
      const int workers,
      const bool parallelSync,
      const bool parallelEntitySync,
      const bool parallelHeap
    )
    {
      sim_Workers = workers;
      sim_ParallelSync = parallelSync;
      sim_ParallelEntitySync = parallelEntitySync;
      sim_ParallelSyncHeap = parallelHeap;
    }

    ~ScopedSimSyncGlobals()
    {
      sim_Workers = prevWorkers;
      sim_ParallelSync = prevParallelSync;
      sim_ParallelEntitySync = prevParallelEntitySync;
      sim_ParallelSyncHeap = prevParallelHeap;
    }

    ScopedSimSyncGlobals(const ScopedSimSyncGlobals&) = delete;
    ScopedSimSyncGlobals& operator=(const ScopedSimSyncGlobals&) = delete;
  };

  void RunAllySyncOverridesTest(
    const int workers,
    const bool parallelEntitySync,
    const bool parallelHeap,
    const bool finishExplicitly
  )
  {
    ScopedSimSyncGlobals guard(workers, true, parallelEntitySync, parallelHeap);

    SSTIEntityVariableData blipEntitySource;
    blipEntitySource.mIntelAttributes.vision = 0x80000018u;
    blipEntitySource.mIntelAttributes.radar = 0u;
    blipEntitySource.mIntelAttributes.sonar = 0u;
    blipEntitySource.mIntelAttributes.omni = 0u;
    blipEntitySource.mScrollBeatStart = {1.0f, 2.0f};
    blipEntitySource.mScrollBeatEnd = {3.0f, 4.0f};

    SSTIEntityVariableData creatorScrollSource;
    creatorScrollSource.mScrollBeatStart = {10.0f, 20.0f};
    creatorScrollSource.mScrollBeatEnd = {30.0f, 40.0f};

    EntityAttributes creatorIntel{};
    creatorIntel.vision = 0x8000001Au;
    creatorIntel.waterVision = 0x80000010u;
    creatorIntel.radar = 0x80000082u;
    creatorIntel.sonar = 0x80000040u;
    creatorIntel.omni = 0x800000C8u;
    creatorIntel.radarStealth = 0x80000028u;
    creatorIntel.sonarStealth = 0x80000020u;
    creatorIntel.cloak = 0x80000014u;

    SSTIUnitVariableData blipUnitSource;
    blipUnitSource.mScriptbits = 0u;
    blipUnitSource.mAttributes.toggleCapsMask = 0u;

    SUnitUpdateOverrides alliedOverrides{};
    alliedOverrides.mHasAllyOverrides = true;
    alliedOverrides.mScriptbits = 0x08u;
    alliedOverrides.mToggleCapsMask = 0x18u;

    SSyncData packet;
    {
      CUnitUpdateFills fills(&packet);

      // Record 0: allied blip (entity scroll + intel overrides, unit toggle overrides).
      auto* unitEntry0 = QueueUnitVariableUpdateDeferred(&packet, 0x30000001, blipUnitSource, alliedOverrides);
      if (unitEntry0 == nullptr) {
        unitEntry0 = QueueUnitVariableUpdate(&packet, 0x30000001, blipUnitSource);
        ASSERT_NE(unitEntry0, nullptr);
        unitEntry0->mVariableData.mScriptbits = alliedOverrides.mScriptbits;
        unitEntry0->mVariableData.mAttributes.toggleCapsMask = alliedOverrides.mToggleCapsMask;
      }

      auto* entityEntry0 = QueueEntityVariableUpdateDeferred(&packet, 0x30000001, blipEntitySource);
      if (entityEntry0 == nullptr) {
        entityEntry0 = QueueEntityVariableUpdate(&packet, 0x30000001, blipEntitySource);
        ASSERT_NE(entityEntry0, nullptr);
      }
      OverrideEntityUpdateScroll(&packet, creatorScrollSource);
      OverrideEntityUpdateIntel(&packet, creatorIntel);

      // Record 1: ordinary non-allied blip (must stay unmodified).
      auto* unitEntry1 = QueueUnitVariableUpdateDeferred(&packet, 0x30000002, blipUnitSource, {});
      if (unitEntry1 == nullptr) {
        unitEntry1 = QueueUnitVariableUpdate(&packet, 0x30000002, blipUnitSource);
        ASSERT_NE(unitEntry1, nullptr);
      }
      auto* entityEntry1 = QueueEntityVariableUpdateDeferred(&packet, 0x30000002, blipEntitySource);
      if (entityEntry1 == nullptr) {
        entityEntry1 = QueueEntityVariableUpdate(&packet, 0x30000002, blipEntitySource);
        ASSERT_NE(entityEntry1, nullptr);
      }

      if (finishExplicitly) {
        fills.Finish();
      }
    }

    ASSERT_EQ(packet.mUnitUpdates.size(), 2u);
    ASSERT_EQ(packet.mEntityUpdates.size(), 2u);

    // Source blip state must remain untouched (no sim mutation).
    EXPECT_EQ(blipEntitySource.mIntelAttributes.radar, 0u);
    EXPECT_EQ(blipEntitySource.mIntelAttributes.omni, 0u);
    EXPECT_FLOAT_EQ(blipEntitySource.mScrollBeatStart.x, 1.0f);
    EXPECT_EQ(blipUnitSource.mScriptbits, 0u);
    EXPECT_EQ(blipUnitSource.mAttributes.toggleCapsMask, 0u);

    // Allied record 0 received both scroll and intel overrides plus toggle overrides.
    const SSTIEntityVariableData& syncedEntity0 = packet.mEntityUpdates[0].mVariableData;
    EXPECT_FLOAT_EQ(syncedEntity0.mScrollBeatStart.x, creatorScrollSource.mScrollBeatStart.x);
    EXPECT_FLOAT_EQ(syncedEntity0.mScrollBeatStart.y, creatorScrollSource.mScrollBeatStart.y);
    EXPECT_FLOAT_EQ(syncedEntity0.mScrollBeatEnd.x, creatorScrollSource.mScrollBeatEnd.x);
    EXPECT_FLOAT_EQ(syncedEntity0.mScrollBeatEnd.y, creatorScrollSource.mScrollBeatEnd.y);
    EXPECT_EQ(syncedEntity0.mIntelAttributes.vision, creatorIntel.vision);
    EXPECT_EQ(syncedEntity0.mIntelAttributes.waterVision, creatorIntel.waterVision);
    EXPECT_EQ(syncedEntity0.mIntelAttributes.radar, creatorIntel.radar);
    EXPECT_EQ(syncedEntity0.mIntelAttributes.sonar, creatorIntel.sonar);
    EXPECT_EQ(syncedEntity0.mIntelAttributes.omni, creatorIntel.omni);
    EXPECT_EQ(syncedEntity0.mIntelAttributes.radarStealth, creatorIntel.radarStealth);
    EXPECT_EQ(syncedEntity0.mIntelAttributes.sonarStealth, creatorIntel.sonarStealth);
    EXPECT_EQ(syncedEntity0.mIntelAttributes.cloak, creatorIntel.cloak);

    const SSTIUnitVariableData& syncedUnit0 = packet.mUnitUpdates[0].mVariableData;
    EXPECT_EQ(syncedUnit0.mScriptbits, 0x08u);
    EXPECT_EQ(syncedUnit0.mAttributes.toggleCapsMask, 0x18u);

    // Non-allied record 1 was not polluted by allied record 0.
    const SSTIEntityVariableData& syncedEntity1 = packet.mEntityUpdates[1].mVariableData;
    EXPECT_FLOAT_EQ(syncedEntity1.mScrollBeatStart.x, 1.0f);
    EXPECT_EQ(syncedEntity1.mIntelAttributes.vision, 0x80000018u);
    EXPECT_EQ(syncedEntity1.mIntelAttributes.radar, 0u);
    EXPECT_EQ(syncedEntity1.mIntelAttributes.sonar, 0u);
    EXPECT_EQ(syncedEntity1.mIntelAttributes.omni, 0u);

    const SSTIUnitVariableData& syncedUnit1 = packet.mUnitUpdates[1].mVariableData;
    EXPECT_EQ(syncedUnit1.mScriptbits, 0u);
    EXPECT_EQ(syncedUnit1.mAttributes.toggleCapsMask, 0u);
  }
} // namespace

TEST(
  AlliedRangeRings,
  SyncOverridesAcrossSerialAndParallelPaths
)
{
  RunAllySyncOverridesTest(0, true, true, true);
  RunAllySyncOverridesTest(2, false, false, true);
  RunAllySyncOverridesTest(2, true, false, true);
  RunAllySyncOverridesTest(2, true, true, true);
  RunAllySyncOverridesTest(2, true, true, false);
}

TEST(
  AlliedRangeRings,
  OverrideEntityUpdateIntelIgnoresNullAndEmpty
)
{
  EntityAttributes intel{};
  intel.radar = 0x80000064u;
  OverrideEntityUpdateIntel(nullptr, intel);

  SSyncData emptyPacket;
  OverrideEntityUpdateIntel(&emptyPacket, intel);
  EXPECT_TRUE(emptyPacket.mEntityUpdates.empty());
}

TEST(
  AlliedRangeRings,
  IsAlliedBlipArmyChecksDirectionAndFake
)
{
  IArmy army0;
  army0.mConstDat.mArmyIndex = 0;
  IArmy army1;
  army1.mConstDat.mArmyIndex = 1;
  IArmy army2;
  army2.mConstDat.mArmyIndex = 2;

  EXPECT_FALSE(IsAlliedBlipArmy(false, nullptr, &army0));
  EXPECT_FALSE(IsAlliedBlipArmy(false, &army1, nullptr));
  EXPECT_FALSE(IsAlliedBlipArmy(false, &army0, &army0));
  EXPECT_FALSE(IsAlliedBlipArmy(false, &army1, &army0));

  // Unidirectional alliance: army1 grants alliance to army0, not vice versa.
  army1.mVarDat.mAllies.Add(0u);
  EXPECT_TRUE(IsAlliedBlipArmy(false, &army1, &army0));
  EXPECT_FALSE(IsAlliedBlipArmy(false, &army0, &army1));
  EXPECT_FALSE(IsAlliedBlipArmy(true, &army1, &army0));

  // Mutual alliance.
  army0.mVarDat.mAllies.Add(1u);
  EXPECT_TRUE(IsAlliedBlipArmy(false, &army1, &army0));
  EXPECT_TRUE(IsAlliedBlipArmy(false, &army0, &army1));

  // Explicit enemy relation stays excluded.
  army2.mVarDat.mEnemies.Add(0u);
  EXPECT_FALSE(IsAlliedBlipArmy(false, &army2, &army0));
}

TEST(
  AlliedRangeRings,
  ApplyAlliedBlipUnitOverridesRespectsOptional
)
{
  SSTIUnitVariableData data;
  data.mScriptbits = 0x01u;
  data.mAttributes.toggleCapsMask = 0x02u;

  ApplyAlliedBlipUnitOverrides(data, std::nullopt);
  EXPECT_EQ(data.mScriptbits, 0x01u);
  EXPECT_EQ(data.mAttributes.toggleCapsMask, 0x02u);

  SAlliedBlipOverrides allied{};
  allied.mScriptbits = 0x08u;
  allied.mToggleCapsMask = 0x18u;
  ApplyAlliedBlipUnitOverrides(data, allied);
  EXPECT_EQ(data.mScriptbits, 0x08u);
  EXPECT_EQ(data.mAttributes.toggleCapsMask, 0x18u);
}

#if SCFA_ARCH_64BIT
TEST(
  AlliedRangeRings,
  UpdateAlliedBlipDeltaSyncInvalidatesColdOnlyWhenNeeded
)
{
  SAllyDeltaSyncState state{};
  std::uint8_t syncColdSent = 1u;

  // 1. Steady non-allied: cold stays valid.
  EXPECT_FALSE(UpdateAlliedBlipDeltaSync(std::nullopt, state, syncColdSent));
  EXPECT_EQ(state.mActive, 0u);
  EXPECT_EQ(state.mToggleCaps, 0u);
  EXPECT_EQ(syncColdSent, 1u);

  // 2. Transition to allied: cold invalidated, state armed.
  SAlliedBlipOverrides allied{};
  allied.mScriptbits = 0x01u;
  allied.mToggleCapsMask = 0x18u;
  EXPECT_TRUE(UpdateAlliedBlipDeltaSync(allied, state, syncColdSent));
  EXPECT_EQ(state.mActive, 1u);
  EXPECT_EQ(state.mToggleCaps, 0x18u);
  EXPECT_EQ(syncColdSent, 0u);

  // 3. Allied with same toggleCapsMask and different scriptbits: hot update suffices.
  syncColdSent = 1u;
  allied.mScriptbits = 0x04u;
  EXPECT_FALSE(UpdateAlliedBlipDeltaSync(allied, state, syncColdSent));
  EXPECT_EQ(state.mActive, 1u);
  EXPECT_EQ(state.mToggleCaps, 0x18u);
  EXPECT_EQ(syncColdSent, 1u);

  // 4. Allied toggleCapsMask change: cold invalidated, mask updated.
  allied.mToggleCapsMask = 0x20u;
  EXPECT_TRUE(UpdateAlliedBlipDeltaSync(allied, state, syncColdSent));
  EXPECT_EQ(state.mActive, 1u);
  EXPECT_EQ(state.mToggleCaps, 0x20u);
  EXPECT_EQ(syncColdSent, 0u);

  // 5. Transition back to non-allied: cold invalidated and tracking cleared.
  syncColdSent = 1u;
  EXPECT_TRUE(UpdateAlliedBlipDeltaSync(std::nullopt, state, syncColdSent));
  EXPECT_EQ(state.mActive, 0u);
  EXPECT_EQ(state.mToggleCaps, 0u);
  EXPECT_EQ(syncColdSent, 0u);

  // 6. Subsequent non-allied: stays steady.
  syncColdSent = 1u;
  EXPECT_FALSE(UpdateAlliedBlipDeltaSync(std::nullopt, state, syncColdSent));
  EXPECT_EQ(syncColdSent, 1u);
}
#endif
