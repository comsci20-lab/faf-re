// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/streams/Stream.h"
#include "platform/Net.h"
#include "platform/Platform.h"

namespace moho
{
  class INetTCPSocket : public scfa::Stream
  {
  public:
    /**
     * Base deleting-destructor entry for TCP stream sockets.
     */
    ~INetTCPSocket() override;

    virtual u_short GetPort() = 0;

    virtual u_long GetPeerAddr() = 0;

    virtual u_short GetPeerPort() = 0;

    /**
     * Initializes stream base and installs INetTCPSocket vtable.
     */
    INetTCPSocket();

    INetTCPSocket(const INetTCPSocket&) = delete;
    INetTCPSocket& operator=(const INetTCPSocket&) = delete;
  };

  /**
   * Opens and connects a TCP stream socket to `address:port`.
   */
  INetTCPSocket* NET_TCPConnect(u_long address, u_short port);
} // namespace moho
