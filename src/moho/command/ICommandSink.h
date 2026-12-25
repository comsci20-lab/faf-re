// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstdint>

#include "CmdDefs.h"
#include "scfa/core/containers/String.h"
#include "moho/ai/CAiReconDBImpl.h"
#include "moho/containers/BVSet.h"
#include "moho/containers/SCoordsVec2.h"
#include "moho/entity/Entity.h"
#include "moho/resource/RResId.h"
#include "SSTICommandIssueData.h"

namespace scfa
{
  struct MD5Digest;
}

namespace moho
{
  struct SOCellPos;
  using CSeqNo = int32_t;

  /**
   * The simulation command stream, as an interface: one virtual per
   * `ECmdStreamOp`, in opcode order apart from `Advance` (opcode 0), which is
   * slot 22. Every change a player makes to the game world is one of these
   * calls. The same call sequence reaches every machine's sim, so the game
   * stays in lockstep.
   *
   * How a command travels:
   *
   *   UI / Lua / console
   *     -> `ISTIDriver` (`CSimDriver`), which takes the driver lock and
   *        returns the beat the command will land on as its "cookie"
   *     -> `CMarshaller`   : this interface, serialising each call as one
   *                          `CMDST_*` message
   *     -> `CClientManagerImpl` / `CClientBase` : per-client queues. Each
   *        beat `CClientBase::UpdateState` merges them into one stream,
   *        emitting `SetCommandSource` whenever the sender changes.
   *     -> `CDecoder`      : reads the merged stream (live or from a replay)
   *                          and calls the same slot on ...
   *     -> `Sim`           : this interface again, applying the command.
   *
   * `Sim` checks every world-changing command against the current command
   * source (`OkayToMessWith`). A command from a source that does not control
   * the army or unit is dropped silently. `CreateUnit`, `CreateProp`,
   * `WarpEntity` and `ExecuteLuaInSim` are cheat commands and are ignored
   * unless cheats are on.
   *
   * There is no virtual destructor slot. Nothing deletes through an
   * `ICommandSink*`; each owner holds its concrete type
   * (`CSimDriver::mMarshaller`, `CSimDriver::mSim`).
   */
  class ICommandSink
  {
  public:
    /**
     * It was formerly cited as `ICommandSink()`, but no constructor path ever calls it. The destructor is user-declared
     * because a trivial one would never be called from a funclet.
     */
    ~ICommandSink() {}

    /**
     * Slot 0 - `CMDST_SetCommandSource` (1): `uint8` source id. Says which player (command source) the commands that
     * follow come from. It is not issued by gameplay code.
     */
    virtual void SetCommandSource(CommandSourceId sourceId) = 0;

    /**
     * Slot 1 - `CMDST_CommandSourceTerminated` (2): no payload. The current source has left the game.
     * `CClientBase::UpdateState` writes it for each of an ejected client's sources once the eject beat is reached.
     */
    virtual void OnCommandSourceTerminated() = 0;

    /**
     * Slot 2 - `CMDST_VerifyChecksum` (3): `MD5Digest` + `CSeqNo` beat. One player's hash of its sim state at a past
     * beat. `CSimDriver` publishes it from the sync path for beats its own sim has hashed.
     */
    virtual void VerifyChecksum(scfa::MD5Digest const&, CSeqNo) = 0;

    /**
     * Slot 3 - `CMDST_RequestPause` (4): no payload. Issued via `ISTIDriver::RequestPause` by
     * `CWldSession::RequestPause`, `SessionRequestPause` (Lua) and the session loader.
     */
    virtual void RequestPause() = 0;

    /**
     * Slot 4 - `CMDST_Resume` (5): no payload. Issued via `ISTIDriver::Resume` by `CWldSession::Resume`,
     * `SessionResume` (Lua) and the Lua debugger's step/resume hooks.
     */
    virtual void Resume() = 0;

    /**
     * Slot 5 - `CMDST_SingleStep` (6): no payload. Issued via `ISTIDriver::SingleStep` by the `WLD_SingleStep` console
     * command. `Sim`: while paused, lets exactly one beat run.
     */
    virtual void SingleStep() = 0;

    /**
     * Slot 6 - `CMDST_CreateUnit` (7): `uint8` army, blueprint id, `SCoordsVec2` position, heading. Cheat. Issued via
     * `ISTIDriver::CreateUnit` by the `CreateUnit` console command and `CreateUnitAtMouse` (Lua).
     */
    virtual void CreateUnit(uint32_t, RResId const&, SCoordsVec2 const&, float) = 0;

    /**
     * Slot 7 - `CMDST_CreateProp` (8): blueprint id + world position. Cheat. Issued via `ISTIDriver::CreateProp` by the
     * `CreateProp` and `LotsOfProps` console commands. `Sim`: creates the prop, unrotated, at the position.
     */
    virtual void CreateProp(const char*, moho::math::Vector3f const&) = 0;

    /**
     * Slot 8 - `CMDST_DestroyEntity` (9): entity id. Nothing in the engine issues it: no caller goes through
     * `ISTIDriver::DestroyEntity`. It is only ever decoded, e.g. from another build's stream.
     */
    virtual void DestroyEntity(EntId) = 0;

    /**
     * Slot 9 - `CMDST_WarpEntity` (10): entity id + `VTransform`. Cheat. Issued via `ISTIDriver::WarpEntity` by the
     * `TeleportSelectedUnits` console command. `Sim`: moves the entity to the transform.
     */
    virtual void WarpEntity(EntId, VTransform const&) = 0;

    /**
     * Slot 10 - `CMDST_ProcessInfoPair` (11): entity id + key + value. A named per-unit setting. The keys `Sim`
     * understands are `SetFireState`, `SetAutoMode`, `SetAutoSurfaceMode`, `SetRepeatQueue`, `SetPaused`, `CustomName`.
     */
    virtual void ProcessInfoPair(EntId entityId, scfa::StrArg key, scfa::StrArg value) = 0;

    /**
     * Slot 11 - `CMDST_IssueCommand` (12): unit id set + command data + clear-queue flag. The ordinary order: move,
     * attack, build, patrol and the rest.
     */
    virtual void
    IssueCommand(BVSet<EntId, EntIdUniverse> const&, SSTICommandIssueData const& commandIssueData, bool flag) = 0;

    /**
     * Slot 12 - `CMDST_IssueFactoryCommand` (13): factory id set + command data + clear-queue flag. An order for a
     * factory's build queue. Issued via `ISTIDriver::IssueFactoryCommand` by `ISSUE_FactoryCommand`.
     */
    virtual void
    IssueFactoryCommand(BVSet<EntId, EntIdUniverse> const&, SSTICommandIssueData const& commandIssueData, bool) = 0;

    /**
     * Slot 13 - `CMDST_IncreaseCommandCount` (14): command id + count. Nothing in the engine issues it through
     * `ISTIDriver::IncreaseCommandCount`.
     */
    virtual void IncreaseCommandCount(CmdId, int) = 0;

    /**
     * Slot 14 - `CMDST_DecreaseCommandCount` (15): command id + count. Issued via `ISTIDriver::DecreaseCommandCount` by
     * `ISSUE_DecreaseCommandCount`, `DeleteCommand` and `DecreaseBuildCountInQueue` (Lua).
     */
    virtual void DecreaseCommandCount(CmdId, int) = 0;

    /**
     * Slot 15 - `CMDST_SetCommandTarget` (16): command id + `SSTITarget`. Re-targets an order already in a queue
     * (dragging a waypoint). Issued via `ISTIDriver::SetCommandTarget` by `ISSUE_SetCommandTarget`.
     */
    virtual void SetCommandTarget(CmdId, SSTITarget const&) = 0;

    /**
     * Slot 16 - `CMDST_SetCommandType` (17): command id + `EUnitCommandType`. Changes what a queued order does. Issued
     * via `ISTIDriver::SetCommandType` when a queue is restarted from one of its commands.
     */
    virtual void SetCommandType(CmdId, EUnitCommandType) = 0;

    /**
     * Slot 17 - `CMDST_SetCommandCells` (18): command id + cell list + target position. The footprint of a formation or
     * area order. The only issuing path is `ISSUE_SetCommandCells`, so it is only ever decoded.
     */
    virtual void
    SetCommandCells(CmdId, scfa::core::FastVector<SOCellPos> const&, moho::math::Vector3<float> const&) = 0;

    /**
     * Slot 18 - `CMDST_RemoveCommandFromQueue` (19): command id + unit id. Takes one unit out of a shared order. Issued
     * via `ISTIDriver::RemoveCommandFromUnitQueue` by `ISSUE_RemoveCommandFromUnitQueue` and `ISSUE_RemoveLastCommand`.
     */
    virtual void RemoveCommandFromUnitQueue(CmdId, EntId) = 0;

    /**
     * Slot 19 - `CMDST_ExecuteLuaInSim` (21): function name + `LuaObject` argument. Cheat. Issued via
     * `ISTIDriver::ExecuteLuaInSim` by `ExecLuaInSim` (Lua).
     */
    virtual void ExecuteLuaInSim(const char*, LuaPlus::LuaObject const&) = 0;

    /**
     * Slot 20 - `CMDST_LuaSimCallback` (22): callback name + `LuaObject` arguments + unit id set. The legal way for UI
     * Lua to ask the sim for something. Issued via `ISTIDriver::LuaSimCallback` by `SimCallback` (Lua).
     */
    virtual void LuaSimCallback(const char*, LuaPlus::LuaObject const&, BVSet<EntId, EntIdUniverse> const&) = 0;

    /**
     * Slot 21 - `CMDST_DebugCommand` (20): command text + mouse world position + focus army + selected entity set. A
     * console command that must run inside the sim. Issued via `ISTIDriver::ExecuteDebugCommand` by `DoSimCommand`.
     */
    virtual void ExecuteDebugCommand(
      const char*,
      moho::math::Vector3<float> const&,
      uint32_t,
      BVSet<EntId, EntIdUniverse> const&
    ) = 0;

    /**
     * Slot 22 - `CMDST_Advance` (0): beat count. Ends a beat: every command before it in the stream belongs to that
     * beat. `CSimDriver`'s issue thread sends it through the marshaller.
     */
    virtual void AdvanceBeat(int) = 0;

    /**
     * Slot 23 - `CMDST_EndGame` (23): no payload. Issued by `CClientManagerImpl::Disconnect`, and by `CReplayClient` at
     * the end of a replay. `Sim`: marks the game as ended. `CDecoder` also closes the recording stream.
     */
    virtual void EndGame() = 0;
  };
} // namespace moho
