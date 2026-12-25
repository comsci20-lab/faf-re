// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "CClientBase.h"
#include "Common.h"
#include "IClientMgrUIInterface.h"
#include "IMessageReceiver.h"
#include "legacy/containers/Vector.h"

namespace scfa
{
  class Stream;
}

namespace moho
{
  class INetConnector;
  class INetConnection;
  struct BVIntSet;
  class IClient;

  class IClientManager : public CMessageDispatcher
  {
  public:
    virtual ~IClientManager();

    virtual IClient* CreateLocalClient(const char* name, int idx, int32_t ownerId, unsigned int sourceId) = 0;

    virtual IClient*
    CreateNetClient(const char* name, int idx, int32_t ownerId, unsigned int sourceId, INetConnection* connection) = 0;

    virtual IClient* CreateReplayClient(scfa::Stream**, BVIntSet*) = 0;

    virtual IClient* CreateNullClient(const char* name, int idx, int32_t ownerId, unsigned int sourceId) = 0;

    virtual INetConnector* GetConnector() = 0;

    virtual size_t NumberOfClients() = 0;

    virtual IClient* GetClient(int idx) = 0;

    virtual IClient* GetClientWithData(int32_t ownerId) = 0;

    virtual IClient* GetLocalClient() = 0;

    virtual void SetUIInterface(IClientMgrUIInterface*) = 0;

    virtual void Cleanup() = 0;

    virtual bool IsEveryoneReady() = 0;

    virtual void SetSimRate(int rate) = 0;

    virtual int GetSimRate() = 0;

    virtual int GetSimRateRequested() = 0;

    virtual void BroadcastIntParam(int value) = 0;

    virtual void ProcessClients(CMessage& msg) = 0;

    virtual void DoBeat() = 0;

    virtual void SelectEvent(HANDLE ev) = 0;

    virtual void GetPartiallyQueuedBeat(int& out) = 0;

    virtual void GetAvailableBeat(int& out) = 0;

    virtual void UpdateStates(int beat) = 0;

    virtual SSendStampWindow GetBetween(int since) = 0;

    virtual SClientBottleneckInfo GetBottleneckInfo() = 0;

    virtual void Debug() = 0;

    virtual void Disconnect() = 0;
  };
} // namespace moho
