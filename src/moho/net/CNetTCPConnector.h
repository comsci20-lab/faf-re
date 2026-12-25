// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "scfa/core/containers/DList.h"
#include "INetConnector.h"
#include "moho/containers/TDatList.h"
#include "moho/misc/WeakObject.h"
#include "platform/Net.h"
#include "platform/Platform.h"

namespace scfa
{
  class PipeStream;
}

namespace moho
{
  class CNetTCPConnection;
  struct SPartialConnection;

  /**
   * `WeakPtr<CNetTCPConnector>` that `Pull` and `CNetTCPConnection::Pull` keep
   * on the stack while message handlers run: a handler may destroy the
   * connector, and the destructor's detach is how those frames find out.
   */
  class CNetTCPConnector : public INetConnector, public WeakObject
  {
  public:
    /**
     * Deletes every connection, closes the listening socket and detaches the weak references still held by in-flight
     * `Pull` frames. Pending partial connections are not deleted; only their list head unlinks.
     */
    ~CNetTCPConnector() override;

    /**
     * Self-destruct helper (equivalent to deleting this connector).
     */
    void Destroy() override;

    /**
     * Returns TCP protocol tag.
     */
    ENetProtocolType GetProtocol() override;

    /**
     * Returns local listening port.
     */
    u_short GetLocalPort() override;

    /**
     * Creates an outbound non-blocking TCP connection object.
     */
    INetConnection* Connect(u_long address, u_short port) override;

    /**
     * Finds next pending remote endpoint awaiting accept.
     */
    bool FindNextAddress(u_long& outAddress, u_short& outPort) override;

    /**
     * Accepts endpoint into active connection list or creates placeholder.
     */
    INetConnection* Accept(u_long address, u_short port) override;

    /**
     * Rejects endpoint pending connection.
     */
    void Reject(u_long address, u_short port) override;

    /**
     * Polls listener/partials/connections and advances TCP handshake/data flow.
     */
    void Pull() override;

    /**
     * Flushes all TCP connection outbound queues.
     */
    void Push() override;

    /**
     * Redirects socket network events to supplied event handle.
     */
    void SelectEvent(HANDLE ev) override;

    /**
     * Returns empty stamp snapshot for legacy TCP path.
     */
    SSendStampWindow SnapshotSendStamps(int32_t since) override;

    /**
     * Initializes TCP connector around already-open listening socket.
     */
    explicit CNetTCPConnector(platform::net::Socket socket) noexcept;

    /**
     * Binds accepted partial socket stream to a TCP connection.
     */
    void ReadFromStream(platform::net::Socket socket, u_long address, u_short port, scfa::PipeStream& stream);

    /**
     * Returns currently selected socket-event handle for this connector.
     */
    [[nodiscard]] HANDLE GetSelectedEventHandle() const noexcept;

  private:
    friend class CNetTCPConnection;
    friend struct SPartialConnection;

    platform::net::Socket mSocket{platform::net::kInvalidSocket};
    scfa::DList<CNetTCPConnection> mConnections;
    TDatList<SPartialConnection, void> mPartials;
    HANDLE mHandle{nullptr};
  };
} // namespace moho
