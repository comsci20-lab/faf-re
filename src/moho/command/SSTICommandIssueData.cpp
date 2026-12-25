// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/command/SSTICommandIssueData.h"

#include "lua/LuaObject.h"
#include "moho/ai/EAiTargetType.h"
#include "moho/command/SSTITarget.h"
#include "moho/sim/SOCellPos.h"
#include "moho/math/Quaternion.h"
#include "moho/math/Vector3.h"

namespace
{
  /**
   * Rebinds one `FastVectorN<SOCellPos, 2>` destination lane to inline storage, then copies source payload/storage into
   * the destination using the legacy runtime-view copy helper path.
   */
  [[nodiscard]] scfa::fastvector_n<moho::SOCellPos, 2>& CopySOCellPosFastVectorN2(
    scfa::fastvector_n<moho::SOCellPos, 2>& destination,
    const scfa::fastvector_n<moho::SOCellPos, 2>& source
  )
  {
    (void)scfa::FastVectorN2RebindAndCopy(&destination, &source);
    return destination;
  }

} // namespace

namespace moho
{
  /**
   * Default-initializes the command-issue payload for a given command type. The three id/index lanes (`nextCommandId`,
   * `unk04`, `mIndex`) are all seeded to `-1`.
   */
  SSTICommandIssueData::SSTICommandIssueData(
    const EUnitCommandType commandType
  )
    : nextCommandId(-1)
    , unk04(-1)
    , mIndex(-1)
    , mCommandType(commandType)
    , mTarget{EAiTargetType::AITARGET_None, {0xF0000000u}, {moho::math::Vector3f{0.0f, 0.0f, 0.0f}}}
    , mTarget2{EAiTargetType::AITARGET_None, {0xF0000000u}, {moho::math::Vector3f{0.0f, 0.0f, 0.0f}}}
    , unk38(-1)
    , mOri(1.0f, 0.0f, 0.0f, 0.0f)
    , unk4C(1.0f)
    , mBlueprint(nullptr)
    , unk54(0)
    , mCells{}
    , unk70(1)
    , unk74(1)
    , mObject{}
    , mLuaState(nullptr)
    , mUnitCommand(nullptr)
    , mCommandQueue(nullptr)
  {}

  /**
   * Copy-constructs every command-issue payload lane, including fastvector
   * cell storage and embedded Lua object state.
   */
  SSTICommandIssueData::SSTICommandIssueData(
    const SSTICommandIssueData& other
  )
    : nextCommandId(other.nextCommandId)
    , unk04(other.unk04)
    , mIndex(other.mIndex)
    , mCommandType(other.mCommandType)
    , mTarget(other.mTarget)
    , mTarget2(other.mTarget2)
    , unk38(other.unk38)
    , mOri(other.mOri)
    , unk4C(other.unk4C)
    , mBlueprint(other.mBlueprint)
    , unk54(other.unk54)
    , mCells{}
    , unk70(other.unk70)
    , unk74(other.unk74)
    , mObject(other.mObject)
    , mLuaState(other.mLuaState)
    , mUnitCommand(other.mUnitCommand)
    , mCommandQueue(other.mCommandQueue)
  {
    (void)CopySOCellPosFastVectorN2(mCells, other.mCells);
  }

  /**
   * Runs the implicit compiler-generated reverse-order member destruction sequence: `LuaPlus::LuaObject::~LuaObject` on
   * `mObject`, followed by `scfa::core::FastVectorN<SOCellPos, 2>:: ~FastVectorN` on `mCells`.
   */
  SSTICommandIssueData::~SSTICommandIssueData() = default;
} // namespace moho
