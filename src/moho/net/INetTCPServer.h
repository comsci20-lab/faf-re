// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "platform/Net.h"
#include "platform/Platform.h"

namespace moho
{
  class INetTCPSocket;

  class INetTCPServer
  {
  public:
    /**
     * Base deleting-destructor entry for TCP server interface.
     */
    virtual ~INetTCPServer();

    virtual u_short GetLocalPort() = 0;

    virtual INetTCPSocket* Accept() = 0;

    virtual void CloseSocket() = 0;

    /**
     * Initializes interface vtable for TCP server instances.
     */
    INetTCPServer();

    INetTCPServer(const INetTCPServer&) = delete;
    INetTCPServer& operator=(const INetTCPServer&) = delete;
  };

  /**
   * Creates a listening TCP server socket bound to `hostAddress:port`.
   */
  INetTCPServer* NET_CreateTCPServer(u_long hostAddress, u_short port);
} // namespace moho
