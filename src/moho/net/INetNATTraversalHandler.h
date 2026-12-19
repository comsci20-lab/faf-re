// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>

#include <sys/types.h> // u_long, u_short

#include "CMessage.h"

namespace moho
{
  class INetNATTraversalHandler
  {
  public:
    /**
     * Initializes a NAT traversal message by resetting payload and writing
     * packet-type byte `PT_NATTraversal` (8).
     */
    virtual void PrepareTraversalMessage(CMessage* msg) = 0;

    /**
     * Queues raw NAT traversal payload for UDP send toward (`addr`,`port`).
     */
    virtual void ReceivePacket(u_long addr, u_short port, const char* dat, size_t size) = 0;

  protected:
    /**
     * Unwind funclets only ever run destructors, so this is not the constructor; the constructor is implicit and
     * inlined at every construction site.
     */
    ~INetNATTraversalHandler() {}
  };
} // namespace moho
