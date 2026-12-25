// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include "legacy/containers/String.h"
#include "platform/NanSign.h"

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
     * No float and no structure leaves by its bytes, see BinaryReader::Read.
     */
    template <class T>
      requires(!std::is_void_v<T> && !std::is_integral_v<T> && !std::is_enum_v<T>)
    void Write(const T* data, std::size_t size) const = delete;

    /**
     * Writes one NUL-terminated legacy string payload.
     */
    void WriteString(const fa::string& value) const;

    /**
     * Writes one optional NUL-terminated legacy string payload.
     */
    void WriteString(const fa::string* value) const;

    /**
     * Writes one scalar by its bytes. A float leaves as a PC holds it, see BinaryReader::ReadExact.
     */
    template <class TValue>
      requires(std::is_arithmetic_v<TValue> || std::is_enum_v<TValue>)
    void Write(
      const TValue& value
    ) const
    {
      if constexpr (std::is_floating_point_v<TValue> && platform::kNanSignDiffers) {
        const TValue onPc = platform::NanToPc(value);
        Write(static_cast<const void*>(&onPc), sizeof(onPc));
      } else {
        Write(static_cast<const void*>(&value), sizeof(value));
      }
    }

    /**
     * Writes a structure that holds floats alone, see BinaryReader::ReadFloats.
     */
    template <class Floats>
    void WriteFloats(
      const Floats& value
    ) const
    {
      const Floats onPc = platform::NansToPc(value);
      Write(static_cast<const void*>(&onPc), sizeof(onPc));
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
