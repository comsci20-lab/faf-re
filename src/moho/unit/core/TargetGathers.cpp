// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/core/TargetGathers.h"

#include <array>
#include <deque>
#include <unordered_map>
#include <vector>

#include "scfa/core/utils/Logging.h"
#include "moho/console/CConCommand.h"
#include "moho/entity/EntityDb.h"
#include "moho/sim/Sim.h"
#include "moho/sim/SimWorkerPool.h"
#include "moho/unit/core/Unit.h"
#include "moho/sim/CArmyImpl.h"
#include "moho/sim/COGrid.h"

namespace moho
{
  bool sim_ParallelTargetGather = true;
  TConVar<bool> gTConVar_sim_ParallelTargetGather(
    "sim_ParallelTargetGather",
    "The units around a unit that is about to search for targets are gathered on sim workers (when sim_Workers > 0); "
    "the result is the serial one.",
    &sim_ParallelTargetGather
  );

  namespace
  {
    struct SDue
    {
      std::uint32_t mEntityId = 0u;
      std::uint32_t mTick = 0u;
      float mRadius = 0.0f;
    };
    struct SGather
    {
      const Unit* mUnit = nullptr;
      float mRadius = 0.0f;
      moho::math::Vector3f mCenter{};
      std::uint64_t mSkipArmies = 0u; // sim_TargetSkipAllyCells: the ally mask the gather skipped with
      scfa::core::FastVectorN<CollisionResult, 10> mHits;
    };

    /**
     * The mask the unit's own gather would skip with now (0: none), as Unit::UpdateBlipsInRange computes it.
     */
    [[nodiscard]] std::uint64_t SkipArmiesOf(
      const Unit& unit
    ) noexcept
    {
#if SCFA_ARCH_64BIT
      return (sim_TargetSkipAllyCells && unit.ArmyRef != nullptr) ? COGRID_AllyArmyBits(unit.ArmyRef->mVarDat.mAllies)
                                                                  : 0u;
#else
      (void)unit;
      return 0u;
#endif
    }

    constexpr std::uint32_t kTicksAhead = 64u;
    std::array<std::vector<SDue>, kTicksAhead> sDue; // by tick
    std::deque<SGather> sGathers;                    // the first sGatherCount hold this tick's
    std::size_t sGatherCount = 0u;
    std::unordered_map<const Unit*, std::size_t> sPlaces;
    COGrid* sGrid = nullptr;
    std::uint64_t sVersion = 0u;
    std::uint32_t sTick = 0u;
    std::uint64_t sTaken = 0u;
    std::uint64_t sStale = 0u;
    std::uint64_t sMissed = 0u;
  } // namespace

  void GATHER_PrepareTargets(
    Sim& sim
  )
  {
    sGatherCount = 0u;
    sPlaces.clear();
    std::vector<SDue>& due = sDue[sim.mCurTick % kTicksAhead];
    if (
      !sim_ParallelTargetGather || !CSimWorkerPool::ParallelEnabled() || sim.mOGrid == nullptr ||
      sim.mEntityDB == nullptr
    ) {
      due.clear();
      return;
    }
    for (const SDue& entry : due) {
      if (entry.mTick != sim.mCurTick) {
        continue; // from another game
      }
      Entity* const entity = sim.mEntityDB->FindEntityById(entry.mEntityId);
      Unit* const unit = entity != nullptr ? entity->IsUnit() : nullptr;
      if (unit == nullptr) {
        continue;
      }
      if (sGatherCount == sGathers.size()) {
        sGathers.emplace_back();
      }
      SGather& gather = sGathers[sGatherCount];
      gather.mUnit = unit;
      gather.mRadius = entry.mRadius;
      gather.mCenter = unit->GetPosition();
      gather.mSkipArmies = SkipArmiesOf(*unit);
      sPlaces[unit] = sGatherCount++;
    }
    due.clear();
    sGrid = sim.mOGrid;
    sVersion = gUnitPlacesVersion;
    sTick = sim.mCurTick;
    CSimWorkerPool::Get().ParallelFor(sGatherCount, 4u, [](const std::size_t begin, const std::size_t end) {
      for (std::size_t i = begin; i < end; ++i) {
        SGather& gather = sGathers[i];
        EntitiesAroundPoint(gather.mHits, gather.mRadius, *sGrid, ENTITYTYPE_Unit, gather.mCenter, gather.mSkipArmies);
      }
    });
    if (sim.mCurTick % 5000u == 0u && sTaken + sStale + sMissed != 0u) {
      scfa::Logf(
        "sim_ParallelTargetGather: %llu gathers taken, %llu out of date, %llu not prepared",
        static_cast<unsigned long long>(sTaken),
        static_cast<unsigned long long>(sStale),
        static_cast<unsigned long long>(sMissed)
      );
    }
  }

  const scfa::core::FastVectorN<CollisionResult, 10>* GATHER_TakeTargets(
    const Unit& unit,
    const float radius,
    const moho::math::Vector3f& center
  )
  {
    if (sGatherCount == 0u || sGrid != unit.SimulationRef->mOGrid || sTick != unit.SimulationRef->mCurTick) {
      return nullptr;
    }
    const auto found = sPlaces.find(&unit);
    if (found == sPlaces.end()) {
      ++sMissed;
      return nullptr;
    }
    const SGather& gather = sGathers[found->second];
    if (
      sVersion != gUnitPlacesVersion || gather.mRadius != radius || gather.mCenter.x != center.x ||
      gather.mCenter.y != center.y || gather.mCenter.z != center.z || gather.mSkipArmies != SkipArmiesOf(unit)
    ) {
      ++sStale;
      return nullptr;
    }
    ++sTaken;
    return &gather.mHits;
  }

  void GATHER_NoteTargets(
    const Unit& unit,
    const float radius,
    const std::uint32_t tick,
    const std::uint32_t lastTick
  )
  {
    const std::uint32_t period = tick - lastTick;
    if (sim_ParallelTargetGather && period > 0u && period < kTicksAhead && CSimWorkerPool::ParallelEnabled()) {
      sDue[(tick + period) % kTicksAhead].push_back(SDue{static_cast<std::uint32_t>(unit.id_), tick + period, radius});
    }
  }
} // namespace moho
