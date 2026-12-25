// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "EnumByte.h"
#include "scfa/core/containers/FastVector.h"
#include "platform/Platform.h"

namespace scfa
{
  class Stream;
}

namespace moho
{
  /**
   * Message type byte wrapper.
   */
  struct MessageType : EnumByte
  {
    using EnumByte::EnumByte;
    MessageType() noexcept = default;
  };
  static_assert(sizeof(MessageType) == 0x1, "MessageType size must be 0x1");

  /**
   * Network message data-container.
   */
  struct CMessage
  {
    scfa::core::FastVectorN<char, 64> mBuff; // full wire buffer (type + size + payload)
    int mPos{0};                             // incremental read cursor used by Read()

    /**
     * Initializes inline message storage and resets incremental read cursor.
     */
    CMessage();

    /**
     * Releases heap-backed payload storage (if active) and rebinds vector lanes
     * to inline storage metadata.
     */
    ~CMessage();

    /**
     * Builds a message with a 3-byte header and pre-sized payload area.
     */
    CMessage(MessageType type, size_t size = 0);

    /**
     * Host-build helper (synthetic):
     * Allows direct enum usage (for example `ECmdStreamOp`) without explicit cast wrappers.
     */
    template <U8Enum E>
    explicit CMessage(
      E type,
      size_t size = 0
    )
      : CMessage(MessageType(type), size)
    {}

    /**
     * Host-build helper (synthetic):
     * Deep-copy message payload and read position.
     */
    CMessage(const CMessage& other);

    /**
     * Host-build helper (synthetic):
     * Deep-copy assignment for message payload and read position.
     */
    CMessage& operator=(const CMessage& other);

    /**
     * Host-build helper (synthetic):
     * Move-construct by payload transfer semantics (implemented as safe clone+reset).
     */
    CMessage(CMessage&& other);

    /**
     * Host-build helper (synthetic):
     * Move-assign by payload transfer semantics (implemented as safe clone+reset).
     */
    CMessage& operator=(CMessage&& other);

    /**
     * Stores message wire-size (header + payload) into bytes 1..2.
     */
    void SetSize(
      const size_t size
    )
    {
      mBuff[1] = LOBYTE(size);
      mBuff[2] = HIBYTE(size);
    }

    /**
     * Reads message wire-size (header + payload) from bytes 1..2.
     */
    unsigned short GetSize()
    {
      return MAKEWORD(mBuff[1], mBuff[2]);
    }

    /**
     * Returns whether the 3-byte message header has been read.
     */
    [[nodiscard]]
    bool HasReadLength() const
    {
      return mPos >= 3;
    }

    /**
     * Returns whether `Read` has taken in a header whose wire-size is below the 3-byte header itself. `Read` answers
     * false for such a header on every later call too.
     */
    [[nodiscard]]
    bool HasInvalidLength()
    {
      return HasReadLength() && GetSize() < 3;
    }

    /**
     * Returns message type stored in header byte 0.
     */
    MessageType GetType()
    {
      return MessageType(static_cast<std::uint8_t>(this->mBuff[0]));
    }

    /**
     * Writes message type to header byte 0.
     */
    void SetType(
      const MessageType type
    )
    {
      mBuff[0] = type.raw();
    }

    /**
     * Resizes wire storage to `payloadSize + 3` and writes the two-byte wire-size header.
     */
    void InitializeHeaderForPayloadSize(size_t payloadSize);

    /**
     * Rebuilds wire header for payload size and writes message type byte 0.
     */
    void InitializeHeaderForPayloadSizeAndType(size_t payloadSize, MessageType type);

    template <U8Enum E>
    void SetType(
      E e
    )
    {
      this->mBuff[0] = static_cast<std::uint8_t>(e);
    }

    /**
     * Returns payload size, excluding the 3-byte header.
     */
    int GetMessageSize();

    /**
     * Reads a full message from stream in one blocking call path.
     */
    bool ReadMessage(scfa::Stream* stream);

    /**
     * Incrementally reads header and payload using non-blocking reads.
     */
    bool Read(scfa::Stream* stream);

    /**
     * Appends payload bytes, updates header length, and returns high-byte of wire-size.
     */
    unsigned int Append(const char* ptr, size_t size);

    /**
     * Resets storage to inline buffer and clears read cursor.
     */
    void Clear() noexcept;
  };

} // namespace moho
