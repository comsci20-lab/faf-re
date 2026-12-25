// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "platform/Net.h"
#include "platform/Platform.h"

namespace moho
{
  class INetDatagramSocket;
  struct CMessage;

  class INetDatagramHandler
  {
  public:
    /**
     * Dispatch point for one received UDP datagram with sender endpoint.
     */
    virtual void OnDatagram(CMessage* msg, INetDatagramSocket* socket, u_long address, u_short port) = 0;
  };
} // namespace moho
