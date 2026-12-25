// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "INetTCPServer.h"
#include "platform/Net.h"

namespace moho
{
  /**
   * Log/code strings:
   *  - CNetTCPServerImpl::Accept(): accept() failed: %s
   */
  class CNetTCPServerImpl : public INetTCPServer
  {
  public:
    /**
     * Closes active listening socket and tears down server object.
     */
    ~CNetTCPServerImpl() override;

    /**
     * Returns listening socket's local port.
     */
    u_short GetLocalPort() override;

    /**
     * Accepts next inbound client and wraps it into CNetTCPBuf.
     */
    INetTCPSocket* Accept() override;

    /**
     * Closes listening socket and marks it invalid.
     */
    void CloseSocket() override;

    /**
     * Initializes CNetTCPServerImpl around already-open listening socket.
     */
    explicit CNetTCPServerImpl(platform::net::Socket socket) noexcept;

  private:
    platform::net::Socket mSocket{platform::net::kInvalidSocket};
  };
} // namespace moho
