// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CMessage.h"

#include <cstddef>
#include <stdexcept>
#include <string>

#include "scfa/core/streams/Stream.h"
using namespace moho;

namespace
{
  constexpr std::size_t kHeaderSize = 3;
  constexpr std::size_t kMaxWireSizeExclusive = 0x10000;
} // namespace

/**
 * Initializes inline message storage and resets incremental read cursor.
 */
CMessage::CMessage()
{
  mPos = 0;
}

/**
 * Releases heap-backed payload storage and restores inline-lane ownership.
 */
CMessage::~CMessage()
{
  mBuff.ResetStorageToInline();
}

/**
 * Initializes message buffer with 3-byte header and requested payload space.
 */
CMessage::CMessage(
  const MessageType type,
  size_t size
)
{
  InitializeHeaderForPayloadSizeAndType(size, type);
  mPos = 0;
}

/**
 * Resizes wire storage to `payloadSize + 3` and writes the two-byte wire-size header.
 */
void CMessage::InitializeHeaderForPayloadSize(
  const size_t payloadSize
)
{
  const auto wireSize = payloadSize + kHeaderSize;
  constexpr char fill = 0;
  mBuff.Resize(wireSize, fill);
  SetSize(wireSize);
}

/**
 * Rebuilds wire header for payload size and writes message type byte 0.
 */
void CMessage::InitializeHeaderForPayloadSizeAndType(
  const size_t payloadSize,
  const MessageType type
)
{
  InitializeHeaderForPayloadSize(payloadSize);
  SetType(type);
}

/**
 * Deep-copies message storage and read cursor for host-side containers/callers.
 */
CMessage::CMessage(
  const CMessage& other
)
{
  mBuff.ResetFrom(other.mBuff);
  mPos = other.mPos;
}

/**
 * Deep-copy assignment for message storage and read cursor.
 */
CMessage& CMessage::operator=(
  const CMessage& other
)
{
  if (this == &other) {
    return *this;
  }

  mBuff.ResetFrom(other.mBuff);
  mPos = other.mPos;
  return *this;
}

/**
 * Transfers message state by clone+reset semantics.
 */
CMessage::CMessage(
  CMessage&& other
)
{
  mBuff.ResetFrom(other.mBuff);
  mPos = other.mPos;
  other.Clear();
}

/**
 * Move assignment via clone+reset semantics.
 */
CMessage& CMessage::operator=(
  CMessage&& other
)
{
  if (this == &other) {
    return *this;
  }

  mBuff.ResetFrom(other.mBuff);
  mPos = other.mPos;
  other.Clear();
  return *this;
}

/**
 * Returns payload size (wire-size minus header size).
 */
int CMessage::GetMessageSize()
{
  int size = GetSize();
  if (size >= static_cast<int>(kHeaderSize)) {
    size -= static_cast<int>(kHeaderSize);
  }
  return size;
}

/**
 * Appends raw bytes, updates header size bytes, and returns header high-byte.
 */
unsigned int CMessage::Append(
  const char* ptr,
  const size_t size
)
{
  if (mBuff.Size() + size >= kMaxWireSizeExclusive) {
    throw std::runtime_error{std::string{"Message oversized"}};
  }

  mBuff.InsertAt(mBuff.end_, ptr, &ptr[size]);

  const auto targetSize = mBuff.Size();
  SetSize(targetSize);
  return static_cast<unsigned int>(targetSize >> 8);
}

/**
 * Resets storage to inline vector and clears incremental read cursor.
 */
void CMessage::Clear() noexcept
{
  mBuff.ResetStorageToInline();
  mPos = 0;
}

/**
 * Reads a complete wire message (header first, then payload).
 */
bool CMessage::ReadMessage(
  scfa::Stream* stream
)
{
  constexpr char fill = 0;
  mBuff.Resize(kHeaderSize, fill);
  if (stream->Read(mBuff.start_, kHeaderSize) != kHeaderSize) {
    return false;
  }
  const size_t wireSize = GetSize();
  if (wireSize < kHeaderSize) {
    return false;
  }
  if (wireSize == kHeaderSize) {
    return true;
  }
  mBuff.Resize(wireSize, fill);
  return stream->Read(&mBuff[kHeaderSize], wireSize - kHeaderSize) == wireSize - kHeaderSize;
}

/**
 * Incrementally reads header and payload with non-blocking stream reads. A header claiming fewer than 3 bytes makes
 * this return false for good; callers that read remote streams check `HasInvalidLength()` for it.
 */
bool CMessage::Read(
  scfa::Stream* stream
)
{
  if (!HasReadLength()) {
    if (mBuff.Size() == 0) {
      constexpr char fill = 0;
      mBuff.Resize(kHeaderSize, fill);
    }
    mPos += static_cast<int>(stream->ReadNonBlocking(&mBuff[mPos], kHeaderSize - mPos));
    if (!HasReadLength()) {
      return false;
    }
  }
  const int newSize = GetSize();
  if (newSize < static_cast<int>(kHeaderSize)) {
    return false;
  }
  if (newSize == mPos) {
    return true;
  }
  constexpr char fill = 0;
  mBuff.Resize(newSize, fill);
  mPos += static_cast<int>(stream->ReadNonBlocking(&mBuff[mPos], newSize - mPos));
  return mPos == newSize;
}
