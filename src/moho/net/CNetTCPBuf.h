// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "INetTCPSocket.h"
#include "NetConstants.h"
#include "platform/Net.h"

namespace moho
{
  /**
   * Log/code strings:
   *  - CNetTCPBuf::Write(): send() failed: %s
   *  - CNetTCPBuf::Flush(): send() failed: %s
   *  - CNetTCPBuf::Read(): recv() failed: %s
   */
  class CNetTCPBuf : public INetTCPSocket
  {
  public:
    /**
     * Closes active stream directions and tears down the socket stream.
     */
    ~CNetTCPBuf() override;

    /**
     * Returns local socket port.
     */
    u_short GetPort() override;

    /**
     * Returns connected peer IPv4 address in host byte order.
     */
    u_long GetPeerAddr() override;

    /**
     * Returns connected peer port in host byte order.
     */
    u_short GetPeerPort() override;

    /**
     * Reads bytes using blocking socket behavior.
     */
    size_t VirtRead(char* buff, size_t len) override;

    /**
     * Reads bytes without blocking.
     */
    size_t VirtReadNonBlocking(char* buf, size_t len) override;

    /**
     * Reports read-end-of-stream/failure state.
     */
    bool VirtAtEnd() override;

    /**
     * Writes bytes into the pending send window or directly to socket.
     */
    void VirtWrite(const char* data, size_t size) override;

    /**
     * Flushes pending write-buffer bytes to socket.
     */
    void VirtFlush() override;

    /**
     * Shuts down selected socket directions and closes when both are off.
     */
    void VirtClose(Mode mode) override;

    /**
     * Initializes stream pointers/mode around an already-connected socket.
     */
    explicit CNetTCPBuf(platform::net::Socket socket) noexcept;

  private:
    /**
     * Shared buffered read routine used by blocking/non-blocking variants.
     */
    size_t Read(char* buf, size_t len, bool isBlocking);

    /**
     * Polls the socket with zero-timeout select for readability.
     */
    [[nodiscard]]
    bool Select() const;

    /**
     * Throws `std::runtime_error("socket closed")`.
     */
    [[noreturn]]
    void ThrowSocketClosed() const;

  private:
    static constexpr size_t kChunkSize = kNetIoBufferSize;
    static constexpr size_t kBufferSize = 0x1000;

    platform::net::Socket mSocket{platform::net::kInvalidSocket};
    std::uint32_t mMode{0};
    std::uint8_t mFailed{0};
    char mBuffer[kBufferSize]{};
  };
} // namespace moho
