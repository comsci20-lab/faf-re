// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "INetConnector.h"
#include "platform/Net.h"

namespace moho
{
  /**
   * Null-object connector implementation used when lobby protocol is `kNone`.
   */
  class CNetNullConnector final : public INetConnector
  {
  public:
    /**
     * Constructor lane that installs the CNetNullConnector vtable.
     */
    CNetNullConnector();

    /**
     * Runs deleting-destructor behavior and restores base connector vtable.
     */
    ~CNetNullConnector() override;

    /**
     * Deletes this connector instance.
     */
    void Destroy() override;

    /**
     * Returns `ENetProtocolType::kNone`.
     */
    ENetProtocolType GetProtocol() override;

    /**
     * Returns local port `0`.
     */
    u_short GetLocalPort() override;

    /**
     * No-op connect path; always returns null.
     */
    INetConnection* Connect(u_long address, u_short port) override;

    /**
     * Null connector has no pending peers; always returns false.
     */
    bool FindNextAddress(u_long& outAddress, u_short& outPort) override;

    /**
     * No-op accept path; always returns null.
     */
    INetConnection* Accept(u_long address, u_short port) override;

    /**
     * No-op reject path.
     */
    void Reject(u_long address, u_short port) override;

    void Pull() override;

    void Push() override;

    void SelectEvent(HANDLE ev) override;

    /**
     * Returns an empty send-stamp snapshot (`items` empty, duration/end = 0).
     */
    SSendStampWindow SnapshotSendStamps(int32_t since) override;
  };
} // namespace moho
