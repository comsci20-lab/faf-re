// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "platform/Net.h"
#include "platform/Platform.h"

namespace moho
{
  class INetDatagramHandler;
  struct CMessage;

  class INetDatagramSocket
  {
  public:
    /**
     * Base constructor lane that installs INetDatagramSocket vtable.
     */
    INetDatagramSocket();

    /**
     * Base deleting-destructor slot entry for datagram socket interface.
     */
    virtual ~INetDatagramSocket();

    virtual void SendDefault(CMessage* message, u_short) = 0;

    virtual void Send(CMessage*, u_long address, u_short port) = 0;

    virtual void Pull() = 0;

    virtual HANDLE CreateEvent() = 0;
  };

  /**
   * Opens/configures non-blocking broadcast UDP socket, binds it to `port`, and returns datagram-socket implementation
   * bound to `handler`. On allocation failure, returns null without closing the socket (matches FA/Moho behavior).
   */
  INetDatagramSocket* NET_OpenDatagramSocket(u_short port, INetDatagramHandler* handler);

} // namespace moho
