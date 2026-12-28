// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "legacy/containers/Vector.h"
#include "moho/command/ICommandSink.h"
#include "moho/render/camera/GeomCamera3.h"
#include "platform/Platform.h"
#include "SSyncFilter.h"

namespace moho
{
  class CClientManagerImpl;
  class Sim;
  class CD3DPrimBatcher;
  class ISaveRequest;
  struct SSyncData;

  /**
   * Base simulation-thread interface.
   *
   * from CSimDriver vtable.
   */
  class ISTIDriver
  {
  public:
    /**
     * Initializes one simulation-driver base interface object.
     */
    ISTIDriver();

    // Slot 0.
    virtual ~ISTIDriver();

    // Slot 1.
    virtual void DisconnectClients() = 0;

    // Slot 2.
    virtual void ShutDown() = 0;

    // Slot 3.
    virtual CClientManagerImpl* GetClientManager() = 0;

    // Slot 4.
    virtual void NoOp() = 0;

    // Slot 5.
    // Main dispatch tick: save handling, mode transitions, and sim stepping.
    virtual void Dispatch() = 0;

    // Slot 6.
    virtual void IncrementOutstandingRequests() = 0;

    // Slot 7.
    virtual void DecrementOutstandingRequestsAndSignal() = 0;

    // Slot 8.
    virtual bool HasSyncData() = 0;

    // Slot 9.
    virtual void GetSyncData(SSyncData*& outSyncData) = 0;

    // Slot 10.
    virtual HANDLE GetSyncDataAvailableEvent() = 0;

    // Slot 11.
    virtual double GetSimSpeed() = 0;

    // Slot 12.
    virtual void SetArmyIndex(int armyIndex) = 0;

    // Slot 13.
    virtual void SetGeomCams(const fa::vector<GeomCamera3>& geoCams) = 0;

    // Slot 14.
    virtual void SetSyncFilterMaskA(const SSyncFilterMaskBlock& block) = 0;

    // Slot 15.
    virtual void SetSyncFilterMaskB(const SSyncFilterMaskBlock& block) = 0;

    // Slot 16.
    virtual void SetSyncFilterOptionFlag(bool value) = 0;

    // Slot 17.
    virtual void RequestPause(std::int32_t* outCommandCookie = nullptr) = 0;

    // Slot 18.
    virtual void Resume(std::int32_t* outCommandCookie = nullptr) = 0;

    // Slot 19.
    virtual CmdId SingleStep() = 0;

    // Slot 20.
    virtual CmdId CreateUnit(uint32_t armyIndex, const RResId& id, const SCoordsVec2& pos, float heading) = 0;

    // Slot 21.
    virtual CmdId CreateProp(const char* id, const moho::math::Vector3f& loc) = 0;

    // Slot 22.
    virtual CmdId DestroyEntity(EntId entityId) = 0;

    // Slot 23.
    virtual CmdId WarpEntity(EntId entityId, const VTransform& transform) = 0;

    // Slot 24.
    virtual CmdId ProcessInfoPair(EntId entityId, scfa::StrArg key, scfa::StrArg val) = 0;

    // Slot 25.
    virtual CmdId
    IssueCommand(const BVSet<EntId, EntIdUniverse>& entities, const SSTICommandIssueData& data, bool clear) = 0;

    // Slot 26.
    virtual CmdId
    IssueFactoryCommand(const BVSet<EntId, EntIdUniverse>& entities, const SSTICommandIssueData& data, bool clear) = 0;

    // Slot 27.
    virtual CmdId IncreaseCommandCount(CmdId id, int count) = 0;

    // Slot 28. Returns the resulting command cookie (modeled here as a by-value CmdId).
    virtual CmdId DecreaseCommandCount(CmdId id, int count) = 0;

    // Slot 29.
    virtual CmdId SetCommandTarget(CmdId id, const SSTITarget& target) = 0;

    // Slot 30.
    virtual CmdId SetCommandType(CmdId id, EUnitCommandType type) = 0;

    // Slot 31.
    virtual CmdId SetCommandCells(
      CmdId id,
      const scfa::core::FastVector<SOCellPos>& cells,
      const moho::math::Vector3<float>& target
    ) = 0;

    // Slot 32.
    virtual CmdId RemoveCommandFromUnitQueue(CmdId id, EntId unitId) = 0;

    // Slot 33.
    virtual CmdId ExecuteLuaInSim(const char* lua, const LuaPlus::LuaObject& args) = 0;

    // Slot 34.
    virtual CmdId
    LuaSimCallback(const char* fnName, const LuaPlus::LuaObject& args, const BVSet<EntId, EntIdUniverse>& entities) = 0;

    // Slot 35.
    virtual CmdId ExecuteDebugCommand(
      const char* command,
      const moho::math::Vector3<float>& worldPos,
      uint32_t focusArmy,
      const BVSet<EntId, EntIdUniverse>& entities
    ) = 0;

    // Slot 36.
    virtual Sim* ProcessEvents() = 0;

    // Slot 37.
    virtual void ReleaseInterlockRef() = 0;

    // Slot 38.
    virtual void RequestSaveGame(ISaveRequest* request) = 0;

    // Slot 39.
    virtual void
    DrawNetworkStats(CD3DPrimBatcher* batcher, float anchorX, float anchorY, float scaleX, float scaleY) = 0;

    /**
     * Added in our engine implementation: the newest cookie (what `IssueCommand` and the others return) whose command
     * the data of `beat` holds. A lockstep driver's cookie is the beat itself.
     */
    [[nodiscard]] virtual CmdId TakenCookie(
      const std::int32_t beat
    )
    {
      return static_cast<CmdId>(beat);
    }
  };
} // namespace moho
