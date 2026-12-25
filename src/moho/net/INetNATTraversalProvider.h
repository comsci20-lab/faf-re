// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include <memory>
#include "INetNATTraversalHandler.h"
#include "platform/Net.h"

namespace scfa
{
  class RType;
}

namespace moho
{
  class INetNATTraversalProvider
  {
  public:
    static scfa::RType* sType;

    [[nodiscard]] static scfa::RType* StaticGetClass();

    /**
     * Registers or clears NAT traversal send handler for a local UDP port.
     */
    virtual void SetTraversalHandler(int port, std::shared_ptr<INetNATTraversalHandler>* handler) = 0;

    /**
     * Forwards received NAT payload from connector layer into launcher link command
     * channel (`ProcessNatPacket`).
     */
    virtual void ReceivePacket(u_long address, u_short port, const char* dat, size_t size) = 0;

  protected:
    /**
     * Unwind funclets only ever run destructors, so this is not the constructor; the constructor is implicit and
     * inlined at every construction site.
     */
    ~INetNATTraversalProvider() {}
  };
} // namespace moho
