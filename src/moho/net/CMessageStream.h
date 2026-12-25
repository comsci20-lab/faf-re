// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <utility>

#include "scfa/core/streams/Stream.h"

namespace moho
{
  struct CMessage;

  class CMessageStream : public scfa::Stream
  {
  public:
    enum class Access : std::uint8_t
    {
      kReadOnly,
      kReadWrite
    };

    /**
     * Destroys stream wrapper; does not own backing `CMessage`.
     */
    ~CMessageStream() override;

    /**
     * Copies up to `len` bytes from current read window and advances `mReadHead`.
     */
    size_t VirtRead(char* buff, size_t len) override;

    /**
     * Returns whether read head reached read end.
     */
    bool VirtAtEnd() override;

    /**
     * Writes into payload window and appends overflow bytes to backing `CMessage`.
     */
    void VirtWrite(const char* data, size_t size) override;

    /**
     * Builds a read/write stream view over `msg` payload bytes.
     */
    explicit CMessageStream(CMessage& msg);

    /**
     * Builds a read-only stream view over `msg` payload bytes.
     */
    explicit CMessageStream(CMessage* msg);

    /**
     * Delegates to binary read/write ctor and optionally downgrades to read-only.
     */
    explicit CMessageStream(CMessage& msg, Access access);

    /**
     * Delegates to binary read-only ctor and optionally enables write window.
     */
    explicit CMessageStream(CMessage* msg, Access access);

  private:
    CMessage* mMessage{nullptr};

    /**
     * Compute payload window [start, end) from message buffer.
     */
    static std::pair<char*, char*> PayloadWindow(CMessage& m) noexcept;

    /**
     * Rebind to payload window preserving absolute offsets exactly as in binary code.
     * No defensive clamping is applied.
     */
    void RebindToPayloadUnchecked(std::ptrdiff_t readOff, std::ptrdiff_t writeOffPlus) noexcept;
  };
} // namespace moho
