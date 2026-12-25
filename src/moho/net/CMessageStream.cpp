// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CMessageStream.h"
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <stdexcept>

#include "CMessage.h"
using namespace moho;

namespace
{
  constexpr std::size_t kHeaderSize = 3;
}

/**
 * Destroys stream wrapper; backing message remains owned externally.
 */
CMessageStream::~CMessageStream() = default;

/**
 * Copies at most `len` bytes from read window and advances `mReadHead`.
 */
size_t CMessageStream::VirtRead(
  char* buff,
  size_t len
)
{
  const size_t readable = static_cast<size_t>(mReadEnd - mReadHead);
  if (len > readable) {
    len = readable;
  }

  // Raw message-stream blob copy.
  std::copy_n(mReadHead, len, buff);
  mReadHead += len;
  return len;
}

/**
 * Returns whether stream read cursor reached payload end.
 */
bool CMessageStream::VirtAtEnd()
{
  return mReadHead == mReadEnd;
}

/**
 * Writes into payload window, appends overflow into message buffer, then rebinds pointers.
 */
void CMessageStream::VirtWrite(
  const char* data,
  const size_t size
)
{
  if (mWriteStart == nullptr) {
    throw std::logic_error("Can't write on a read-only message.");
  }

  size_t writeSize = static_cast<size_t>(mWriteEnd - mWriteHead);
  if (writeSize > size) {
    writeSize = size;
  }

  if (writeSize != 0) {
    // Raw message-stream blob copy.
    std::copy_n(data, writeSize, mWriteHead);
    mWriteHead += writeSize;
  }

  const size_t overflowSize = size - writeSize;
  if (overflowSize == 0) {
    return;
  }

  const std::ptrdiff_t readOffset = mReadHead - mReadStart;
  const std::ptrdiff_t writeOffset = mWriteHead - mWriteStart;

  mMessage->Append(data + writeSize, overflowSize);
  RebindToPayloadUnchecked(readOffset, writeOffset + static_cast<std::ptrdiff_t>(overflowSize));
}

/**
 * Constructs a read/write stream over message payload bytes.
 */
CMessageStream::CMessageStream(
  CMessage& msg
)
  : Stream()
  , mMessage(&msg)
{
  auto [begin, end] = PayloadWindow(*mMessage);

  mReadStart = begin;
  mReadHead = begin;
  mReadEnd = end;
  mWriteStart = begin;
  mWriteHead = begin;
  mWriteEnd = end;
}

/**
 * Constructs a read-only stream over message payload bytes.
 */
CMessageStream::CMessageStream(
  CMessage* msg
)
  : Stream()
  , mMessage(msg)
{
  auto [begin, end] = PayloadWindow(*mMessage);

  mReadStart = begin;
  mReadHead = begin;
  mReadEnd = end;
  mWriteStart = nullptr;
  mWriteHead = nullptr;
  mWriteEnd = nullptr;
}

CMessageStream::CMessageStream(
  CMessage& msg,
  const Access access
)
  : CMessageStream(msg)
{
  if (access == Access::kReadOnly) {
    mWriteStart = nullptr;
    mWriteHead = nullptr;
    mWriteEnd = nullptr;
  }
}

CMessageStream::CMessageStream(
  CMessage* msg,
  const Access access
)
  : CMessageStream(msg)
{
  if (access == Access::kReadWrite) {
    mWriteStart = mReadStart;
    mWriteHead = mReadStart;
    mWriteEnd = mReadEnd;
  }
}

std::pair<char*, char*> CMessageStream::PayloadWindow(
  CMessage& m
) noexcept
{
  char* const payloadBegin = m.mBuff.start_ + kHeaderSize;
  const std::size_t messageSize = m.GetSize();
  const std::size_t payloadSize = (messageSize >= kHeaderSize) ? (messageSize - kHeaderSize) : 0;
  return {payloadBegin, payloadBegin + payloadSize};
}

void CMessageStream::RebindToPayloadUnchecked(
  const std::ptrdiff_t readOff,
  const std::ptrdiff_t writeOffPlus
) noexcept
{
  auto [begin, end] = PayloadWindow(*mMessage);

  mReadHead = begin + readOff;
  mReadStart = begin;
  mWriteStart = begin;
  mReadEnd = end;
  mWriteHead = begin + writeOffPlus;
  mWriteEnd = end;
}
