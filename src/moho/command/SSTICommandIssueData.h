// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstdint>

#include "scfa/core/containers/FastVector.h"
#include "lua/LuaObject.h"
#include "moho/sim/SOCellPos.h"
#include "SSTITarget.h"
#include "moho/math/Quaternion.h"

namespace moho
{
  class CUnitCommand;
  class CUnitCommandQueue;
  struct RUnitBlueprint;

  enum class EUnitCommandType : int32_t
  {
    UNITCOMMAND_None = 0x0,
    UNITCOMMAND_Stop = 0x1,
    UNITCOMMAND_Move = 0x2,
    UNITCOMMAND_Dive = 0x3,
    UNITCOMMAND_FormMove = 0x4,
    UNITCOMMAND_BuildSiloTactical = 0x5,
    UNITCOMMAND_BuildSiloNuke = 0x6,
    UNITCOMMAND_BuildFactory = 0x7,
    UNITCOMMAND_BuildMobile = 0x8,
    UNITCOMMAND_BuildAssist = 0x9,
    UNITCOMMAND_Attack = 0xA,
    UNITCOMMAND_FormAttack = 0xB,
    UNITCOMMAND_Nuke = 0xC,
    UNITCOMMAND_Tactical = 0xD,
    UNITCOMMAND_Teleport = 0xE,
    UNITCOMMAND_Guard = 0xF,
    UNITCOMMAND_Patrol = 0x10,
    UNITCOMMAND_Ferry = 0x11,
    UNITCOMMAND_FormPatrol = 0x12,
    UNITCOMMAND_Reclaim = 0x13,
    UNITCOMMAND_Repair = 0x14,
    UNITCOMMAND_Capture = 0x15,
    UNITCOMMAND_TransportLoadUnits = 0x16,
    UNITCOMMAND_TransportReverseLoadUnits = 0x17,
    UNITCOMMAND_TransportUnloadUnits = 0x18,
    UNITCOMMAND_TransportUnloadSpecificUnits = 0x19,
    UNITCOMMAND_DetachFromTransport = 0x1A,
    UNITCOMMAND_Upgrade = 0x1B,
    UNITCOMMAND_Script = 0x1C,
    UNITCOMMAND_AssistCommander = 0x1D,
    UNITCOMMAND_KillSelf = 0x1E,
    UNITCOMMAND_DestroySelf = 0x1F,
    UNITCOMMAND_Sacrifice = 0x20,
    UNITCOMMAND_Pause = 0x21,
    UNITCOMMAND_OverCharge = 0x22,
    UNITCOMMAND_AggressiveMove = 0x23,
    UNITCOMMAND_FormAggressiveMove = 0x24,
    UNITCOMMAND_AssistMove = 0x25,
    UNITCOMMAND_SpecialAction = 0x26,
    UNITCOMMAND_Dock = 0x27,
  };

  /**
   * Network command-issue payload used by CMarshaller command streams.
   *
   * wire offsets come from:
   * - FA `CMarshaller::WriteCommandData`
   */
  struct SSTICommandIssueData
  {
    /**
     * Default-initializes the command-issue payload for a given command type: sets id/index lanes to `-1`, stores the
     * command type, clears both targets to `AITARGET_None`, seeds the orientation quaternion to identity.
     */
    explicit SSTICommandIssueData(EUnitCommandType commandType);

    /**
     * Copy-constructs every command-issue payload lane, including fastvector
     * cell storage and embedded Lua object state.
     */
    SSTICommandIssueData(const SSTICommandIssueData& other);

    /**
     * Destroys the embedded `LuaPlus::LuaObject`, then releases `mCells` fastvector storage (freeing the heap buffer
     * when active and rebinding to the inline lane).
     */
    ~SSTICommandIssueData();

    int32_t nextCommandId;
    int32_t unk04;
    int32_t mIndex;
    EUnitCommandType mCommandType; // serialized as 1 byte in marshaller stream
    SSTITarget mTarget;
    SSTITarget mTarget2;
    int32_t unk38;
    moho::math::Quaternionf mOri;
    float unk4C;
    RUnitBlueprint* mBlueprint;
    int32_t unk54;
    scfa::core::FastVectorN<SOCellPos, 2> mCells;
    int32_t unk70;
    int32_t unk74;
    LuaPlus::LuaObject mObject;
    lua_State* mLuaState;
    CUnitCommand* mUnitCommand;
    CUnitCommandQueue* mCommandQueue;
  };
} // namespace moho
