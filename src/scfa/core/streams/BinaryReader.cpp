// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "BinaryReader.h"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>

#include "Stream.h"
using namespace scfa;

/**
 * Constructs PrematureEOF runtime_error payload ("Premature EOF").
 */
BinaryReader::PrematureEOF::PrematureEOF()
  : std::runtime_error("Early EOF hit")
{}

/**
 * Destroys PrematureEOF exception payload.
 */
BinaryReader::PrematureEOF::~PrematureEOF() noexcept = default;

/**
 * Reads exactly `size` bytes or throws PrematureEOF on underrun.
 */
void BinaryReader::Read(
  void* const buf,
  const size_t size
) const
{
  auto* const bytes = static_cast<char*>(buf);
  Stream* const stream = mStream;
  const char* const readHead = stream->mReadHead;
  const auto available = static_cast<size_t>(stream->mReadEnd - readHead);

  if (size > available) {
    const size_t got = stream->VirtRead(bytes, size);
    if (got != size) {
      throw PrematureEOF();
    }
  } else if (size != 0) {
    // Raw byte-stream read from the buffered read head.
    std::copy_n(readHead, size, bytes);
    stream->mReadHead += size;
  }
}

/**
 * Reads one 32-bit integer into `outValue`, preferring the stream's resident
 * read window and throwing `PrematureEOF` on short reads.
 */
int* BinaryReader::ReadInt(
  int* const outValue
) const
{
  if (outValue == nullptr) {
    throw PrematureEOF();
  }

  *outValue = 0;

  Stream* const stream = mStream;
  const auto available = static_cast<std::size_t>(stream->mReadEnd - stream->mReadHead);
  if (available < sizeof(*outValue)) {
    const std::size_t readCount = stream->VirtRead(reinterpret_cast<char*>(outValue), sizeof(*outValue));
    if (readCount != sizeof(*outValue)) {
      throw PrematureEOF();
    }
    return outValue;
  }

  // Raw byte-stream read from the buffered read head.
  std::memcpy(outValue, stream->mReadHead, sizeof(*outValue));
  stream->mReadHead += sizeof(*outValue);
  return outValue;
}

/**
 * Reads one 32-bit integer and returns it by value via `ReadInt`.
 */
int BinaryReader::ReadInt32() const
{
  int value = 0;
  (void)ReadInt(&value);
  return value;
}

/**
 * Reads one byte from stream input and returns it as unsigned char.
 */
std::uint8_t BinaryReader::ReadChar() const
{
  std::uint8_t value = 0;
  Read(&value, 1U);
  return value;
}

/**
 * Reads one NUL-terminated string from stream bytes.
 */
void BinaryReader::ReadString(
  fa::string* out
) const
{
  std::string ownedValue{};
  Stream* const stream = mStream;

  std::uint8_t nextByte = 0;
  while (true) {
    if (stream->mReadHead == stream->mReadEnd) {
      if (stream->VirtRead(reinterpret_cast<char*>(&nextByte), 1U) < 1U) {
        out->assign_owned(ownedValue);
        return;
      }
    } else {
      nextByte = static_cast<std::uint8_t>(*stream->mReadHead);
      ++stream->mReadHead;
    }

    if (nextByte == 0U) {
      out->assign_owned(ownedValue);
      break;
    }

    ownedValue.push_back(static_cast<char>(nextByte));
  }
}

/**
 * Reads one 32-bit length-prefixed byte string into legacy string storage.
 */
void BinaryReader::ReadLengthPrefixedString(
  fa::string* out
) const
{
  if (out == nullptr) {
    return;
  }

  std::int32_t byteCount = 0;
  ReadExact(byteCount);
  if (byteCount < 0) {
    throw std::runtime_error("InvalidFormat");
  }

  std::string ownedValue(static_cast<std::size_t>(byteCount), '\0');
  if (byteCount > 0) {
    Read(ownedValue.data(), static_cast<std::size_t>(byteCount));
  }

  out->assign_owned(ownedValue);
}
