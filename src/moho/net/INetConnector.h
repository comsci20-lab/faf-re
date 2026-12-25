// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "Common.h"
#include "platform/Net.h"
#include "platform/Platform.h"

namespace moho
{
  class INetConnection;
}

namespace moho
{
  class INetConnector
  {
  public:
    /**
     * Base constructor lane that installs the INetConnector vtable.
     */
    INetConnector();

    /**
     * Deleting-destructor thunk for the interface base.
     */
    virtual ~INetConnector();

    virtual void Destroy() = 0;

    virtual ENetProtocolType GetProtocol() = 0;

    virtual u_short GetLocalPort() = 0;

    virtual INetConnection* Connect(u_long address, u_short port) = 0;

    virtual bool FindNextAddress(u_long& outAddress, u_short& outPort) = 0;

    virtual INetConnection* Accept(u_long address, u_short port) = 0;

    virtual void Reject(u_long address, u_short port) = 0;

    virtual void Pull() = 0;

    virtual void Push() = 0;

    virtual void SelectEvent(HANDLE ev) = 0;

    /**
     * Default no-op debug hook for connectors that do not override it.
     */
    virtual void Debug();

    virtual SSendStampWindow SnapshotSendStamps(int32_t since) = 0;
  };
} // namespace moho
