// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "BinaryWriter.h"
#include <algorithm>
#include <cstring>

#include "Stream.h"

namespace scfa
{
  /**
   * Writes exactly `size` bytes using the stream inline write window when
   * possible, falling back to `VirtWrite` when the inline space is exhausted.
   */
  void BinaryWriter::Write(
    const void* const data,
    const std::size_t size
  ) const
  {
    const auto* const bytes = static_cast<const char*>(data);
    Stream* const targetStream = mStream;
    if (size > static_cast<std::size_t>(targetStream->mWriteEnd - targetStream->mWriteHead)) {
      targetStream->VirtWrite(bytes, size);
      return;
    }

    if (size != 0u) {
      // Raw byte-stream write into the buffered write head.
      std::copy_n(bytes, size, targetStream->mWriteHead);
      targetStream->mWriteHead += size;
    }
  }

  /**
   * Writes one NUL-terminated legacy string payload.
   */
  void BinaryWriter::WriteString(
    const fa::string& value
  ) const
  {
    Write(value.c_str(), value.size() + 1u);
  }

  /**
   * Writes one optional NUL-terminated legacy string payload.
   */
  void BinaryWriter::WriteString(
    const fa::string* const value
  ) const
  {
    if (value == nullptr) {
      static constexpr char kEmptyTerminator = '\0';
      Write(&kEmptyTerminator, 1u);
      return;
    }

    WriteString(*value);
  }

} // namespace scfa
