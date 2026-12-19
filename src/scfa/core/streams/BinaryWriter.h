// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include "legacy/containers/String.h"

namespace scfa
{
  class Stream;

  class BinaryWriter
  {
  public:
    BinaryWriter() = default;

    explicit BinaryWriter(
      Stream* stream,
      const std::uint32_t port = 0u
    )
      : mStream(stream)
      , mPort(port)
    {}

    /**
     * Writes exactly `size` bytes using the stream inline write window when
     * possible, falling back to `VirtWrite` on short local space.
     */
    void Write(const void* data, std::size_t size) const;

    /**
     * Writes one NUL-terminated legacy string payload.
     */
    void WriteString(const fa::string& value) const;

    /**
     * Writes one optional NUL-terminated legacy string payload.
     */
    void WriteString(const fa::string* value) const;

    /**
     * Writes one trivially-copyable scalar by raw bytes.
     */
    template <class TValue>
      requires std::is_trivially_copyable_v<TValue>
    void Write(
      const TValue& value
    ) const
    {
      Write(&value, sizeof(value));
    }

    [[nodiscard]] Stream* stream() const noexcept
    {
      return mStream;
    }

  private:
    Stream* mStream = nullptr;
    [[maybe_unused]] std::uint32_t mPort = 0u;
  };
} // namespace scfa
