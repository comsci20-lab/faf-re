// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "UserArmy.h"

#include <utility>
#include <cstring>
#include <string>

#include "lua/LuaObject.h"
#include "moho/console/CVarAccess.h"
#include "moho/math/GridPos.h"
#include "moho/sim/CWldSession.h"
#include "moho/unit/core/UserUnit.h"

namespace moho
{
  namespace
  {
    [[nodiscard]] constexpr bool HasReconMask(
      const UserArmy::EReconGridMask value,
      const UserArmy::EReconGridMask flag
    )
    {
      return (std::to_underlying(value) & std::to_underlying(flag)) != 0u;
    }

    constexpr const char* kInvalidArmyMessage = "Unknown army %d";
    constexpr const char* kInvalidArmyOneBasedMessage = "Unknown army %d. (Use a 1-based index)";
    constexpr const char* kUnknownArmyMessage = "No such army: %s";
    constexpr const char* kUnexpectedArmyTypeMessage = "Wrong data type for army object";
  } // namespace

  /**
   * Constructs the serialized army payload through the base subobject, clears the weak-reference chain head, binds the
   * owning session, brings the three runtime registries up empty.
   */
  UserArmy::UserArmy(
    CWldSession* const session,
    const SSTIArmyConstantData& constantData
  )
    : SSTIArmyConstantData()
    , mVarDat()
    , mWeakRefs{}
    , mSession(session)
    , mAvatars()
    , mEngineers{}
    , mFactories{}
  {
    // All three registries were just brought up empty - the avatar vector has
    // `begin() == end()` and both trees hold nothing but their head sentinel -
    // so every one of those calls is a provable no-op and is not reproduced
    // here.

    (void)AssignArmyConstantData(constantData, this);
  }

  /**
   * Runs the army-mirror teardown the session drives when a world session unwinds. The destructor body proper empties
   * the three runtime registries.
   */
  UserArmy::~UserArmy()
  {
    // ---- destructor body --------------------------
    //
    // `mAvatars.clear()`, whose `_Destroy` is `~WeakPtr` per element.
    mAvatars.clear();

    // Both idle registries are cleared, the set's whole-tree erase inlined at
    // each site.
    mEngineers.Clear();
    mFactories.Clear();

    // ---- member unwind ----------------------------
    //
    // The compiler then destroys `mFactories` and `mEngineers` (erase and free
    // the head), `mAvatars` (free the buffer), and `mWeakRefs`, whose
    // destructor drops every weak reference still aimed at this army.

    // `IArmy::~IArmy`: the `SSTIArmyVariableData` member followed by the
    // `SSTIArmyConstantData` base subobject, both emitted by the compiler.
  }

  fa::vector<WeakPtr<UserUnit>> UserArmy::GetAvatars() const
  {
    return mAvatars;
  }

  WeakSet<UserUnit> UserArmy::GetIdleEngineers()
  {
    return mEngineers;
  }

  WeakSet<UserUnit> UserArmy::GetIdleFactories()
  {
    return mFactories;
  }

  std::shared_ptr<CIntelGrid> UserArmy::GetExploredReconGrid() const
  {
    return mVisionReconGrid;
  }

  std::shared_ptr<CIntelGrid> UserArmy::GetFogReconGrid() const
  {
    return mWaterReconGrid;
  }

  bool UserArmy::IsAlly(
    const std::uint32_t armyIndex
  ) const
  {
    if (armyIndex == 0xFFFFFFFFu) {
      return false;
    }

    return mVarDat.mAllies.Contains(armyIndex);
  }

  /**
   * Enemy mirror of IsAlly — tests membership of `armyIndex` in this army's
   * enemy bit-set.
   */
  bool UserArmy::IsEnemy(
    const std::uint32_t armyIndex
  ) const
  {
    if (armyIndex == 0xFFFFFFFFu) {
      return false;
    }

    return mVarDat.mEnemies.Contains(armyIndex);
  }

  bool UserArmy::CanSeeCell(
    const std::int32_t x,
    const std::int32_t z,
    const EReconGridMask gridMask
  ) const
  {
    CIntelGrid* const exploredGrid = mVisionReconGrid.get();
    if (!exploredGrid) {
      return true;
    }
    if (!console::RenderFogOfWarEnabled()) {
      return true;
    }

    const bool useFog = HasReconMask(gridMask, EReconGridMask::Fog);
    const bool useExplored = HasReconMask(gridMask, EReconGridMask::Explored);

    if (useExplored && exploredGrid->IsVisible(x, z)) {
      return true;
    }
    if (useFog && mWaterReconGrid && mWaterReconGrid->IsVisible(x, z)) {
      return true;
    }

    const fa::vector<UserArmy*>& armies = mSession->userArmies;
    for (std::size_t i = 0; i < armies.size(); ++i) {
      UserArmy* const ally = armies[i];
      if (ally == this || !ally->IsAlly(mArmyIndex)) {
        continue;
      }

      if (useExplored) {
        const std::shared_ptr<CIntelGrid> allyExploredGrid = ally->GetExploredReconGrid();
        if (!allyExploredGrid || allyExploredGrid->IsVisible(x, z)) {
          return true;
        }
      }

      if (useFog) {
        const std::shared_ptr<CIntelGrid> allyFogGrid = ally->GetFogReconGrid();
        if (!allyFogGrid || allyFogGrid->IsVisible(x, z)) {
          return true;
        }
      }
    }

    return false;
  }

  bool UserArmy::CanSeePoint(
    const moho::math::Vector3f& worldPos,
    const EReconGridMask gridMask
  ) const
  {
    CIntelGrid* const exploredGrid = mVisionReconGrid.get();
    if (!exploredGrid) {
      return true;
    }
    if (!console::RenderFogOfWarEnabled()) {
      return true;
    }

    moho::math::Vector3f cellPos = worldPos;
    const GridPos gridCell(&cellPos, exploredGrid->mGridSize);
    return CanSeeCell(gridCell.x, gridCell.z, gridMask);
  }

  /**
   * Resolves one Lua user-army selector (1-based numeric index or army name)
   * to one `UserArmy*` in the active world session.
   */
  UserArmy* USER_ResolveArmyFromLuaState(
    LuaPlus::LuaState* const state,
    const LuaPlus::LuaObject& armyObject
  )
  {
    CWldSession* const session = WLD_GetActiveSession();
    if (!session) {
      return nullptr;
    }

    const fa::vector<UserArmy*>& userArmies = session->userArmies;
    const int armyCount = static_cast<int>(userArmies.size());
    UserArmy* resolved = nullptr;

    if (armyObject.IsNumber()) {
      const int requestedArmy = armyObject.GetInteger();
      const int zeroBasedArmy = requestedArmy - 1;
      if (zeroBasedArmy < 0) {
        LuaPlus::LuaState::Error(state, kInvalidArmyOneBasedMessage, requestedArmy);
      } else if (
        zeroBasedArmy >= armyCount || (resolved = userArmies[static_cast<std::size_t>(zeroBasedArmy)]) == nullptr
      ) {
        LuaPlus::LuaState::Error(state, kInvalidArmyMessage, zeroBasedArmy);
      }
      return resolved;
    }

    if (armyObject.IsString()) {
      const char* const requestedNameCStr = armyObject.GetString();
      const std::string requestedName = requestedNameCStr ? requestedNameCStr : "";

      for (int index = 0; index < armyCount; ++index) {
        UserArmy* const candidate = userArmies[static_cast<std::size_t>(index)];
        const char* const candidateName = candidate ? candidate->mArmyName.c_str() : nullptr;
        if (candidateName != nullptr && _stricmp(candidateName, requestedName.c_str()) == 0) {
          resolved = candidate;
          break;
        }
      }

      if (!resolved) {
        LuaPlus::LuaState::Error(state, kUnknownArmyMessage, requestedName.c_str());
      }
      return resolved;
    }

    LuaPlus::LuaState::Error(state, kUnexpectedArmyTypeMessage);
    return nullptr;
  }
} // namespace moho
