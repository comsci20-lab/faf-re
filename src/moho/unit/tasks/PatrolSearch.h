// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <span>

#include "moho/sim/COGrid.h"
#include "moho/sim/IArmy.h"
#include "platform/PlatformDefines.h"
#include "scfa/core/containers/FastVector.h"
#include "scfa/core/utils/Global.h"

#if SCFA_ARCH_64BIT
namespace moho
{
  /**
   * Added in our engine implementation (`sim_PatrolCandidates`): the `UnitArmyBit`s of the armies whose units `army`'s
   * patrols always refuse: neutral ones, and its own and allied ones unless `alliesCount` (damaged allies get help).
   */
  [[nodiscard]] inline std::uint64_t PATROL_RefusedArmies(
    const IArmy& army,
    const bool alliesCount
  ) noexcept
  {
    const auto own = static_cast<std::uint32_t>(army.mConstDat.mArmyIndex);
    const std::uint64_t ownBit = own < 63u ? 1ull << own : 0u;
    // As GetAllianceWith tests them: its own army first, then the neutrals before the allies.
    const std::uint64_t neutrals = COGRID_AllyArmyBits(army.mVarDat.mNeutrals) & ~ownBit;
    return alliesCount ? neutrals : neutrals | ownBit | COGRID_AllyArmyBits(army.mVarDat.mAllies);
  }

  /**
   * Added in our engine implementation (`sim_PatrolCandidates`): the full gather's first nearest accepted hit, with the
   * box test last. False when a tie's order can't be told. What `sweep` answers may not depend on the order of asking.
   */
  template <class TSweep>
  [[nodiscard]] bool PATROL_FindNearest(
    TSweep& sweep,
    EntityOccupationManager& manager,
    SPatrolProps& kept,
    Entity*& best
  )
  {
    best = nullptr;
    float bestDistanceSq = scfa::pInf;
    const SPatrolProp* bestProp = nullptr;
    const std::span<SPatrolProp> props = sweep.CountsProps() ? std::span(kept.mProps) : std::span<SPatrolProp>();
    for (SPatrolProp& prop : props) {
      const float distanceSq = sweep.WeightedDistanceSq(prop.mPosition, 1.0f); // a prop's weight
      float weight = 1.0f;
      if (
        !(bestDistanceSq > distanceSq) || prop.mBoxTest == SPatrolProp::EBoxTest::Miss ||
        !sweep.Accepts(prop.mEntity, weight)
      ) {
        continue;
      }
      if (prop.mBoxTest == SPatrolProp::EBoxTest::Open) {
        const bool hits = COGRID_BoxHitsEntity(kept.mBox, kept.mBounds, *prop.mEntity);
        prop.mBoxTest = hits ? SPatrolProp::EBoxTest::Hit : SPatrolProp::EBoxTest::Miss;
        if (!hits) {
          continue;
        }
      }
      bestDistanceSq = distanceSq;
      best = prop.mEntity;
      bestProp = &prop;
    }

    scfa::core::FastVectorN<CollisionShapeBase*, 256> units;
    const int unitCount = manager.GatherUnmarkedUnitsInRect(units, kept.mRect, ENTITYTYPE_Unit, sweep.RefusedArmies());
    for (int index = 0; index < unitCount; ++index) {
      Entity* const candidate = CollisionShape<Entity>::OwnerOf(units.start_[index]);
      float weight = 1.0f;
      if (!sweep.Accepts(candidate, weight)) {
        continue;
      }
      const float distanceSq = sweep.WeightedDistanceSq(candidate->mVarDat.mCurTransform.pos_, weight);
      if (!(bestDistanceSq > distanceSq)) {
        if (bestProp == nullptr || distanceSq != bestDistanceSq) {
          continue;
        }
        // As near as the best prop: the one the full gather meets first wins, in one cell the unit.
        std::uint32_t walk = 0u;
        if (!COGRID_FirstCellWalkIndex(manager, kept.mRect, *candidate, walk)) {
          return false;
        }
        if (walk > bestProp->mWalk) {
          continue;
        }
      }
      if (!COGRID_BoxHitsEntity(kept.mBox, kept.mBounds, *candidate)) {
        continue;
      }
      bestDistanceSq = distanceSq;
      best = candidate;
      bestProp = nullptr;
    }
    return true;
  }
} // namespace moho
#endif
