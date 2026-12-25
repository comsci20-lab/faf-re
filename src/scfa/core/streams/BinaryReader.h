// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <array>
#include <memory>
#include <stdexcept>

#include "legacy/containers/String.h"
#include "platform/NanSign.h"

namespace scfa
{
  class Stream;

  class BinaryReader
  {
  public:
    struct PrematureEOF : std::runtime_error
    {
      /**
       * Constructs PrematureEOF runtime_error payload ("Premature EOF").
       */
      PrematureEOF();
      /**
       * Destroys PrematureEOF exception payload.
       */
      ~PrematureEOF() noexcept override;
    };

    BinaryReader() = default;
    explicit BinaryReader(
      Stream* s,
      const std::uint32_t port = 0
    )
      : mStream(s)
      , mPort(port)
    {}

    /**
     * Reads exactly `size` bytes or throws `PrematureEOF` when source underruns.
     */
    void Read(void* buf, size_t size) const;

    /**
     * No float and no structure comes in by its bytes: a float takes ReadExact, several ReadExactArray, a structure of
     * floats alone ReadFloats, one without a float ReadWithoutFloats. So the compiler finds each read that would leave
     * a NaN with a PC's sign on ARM64 (https://github.com/Draiget/scfa-re/issues/978).
     */
    template <class T>
      requires(!std::is_void_v<T> && !std::is_integral_v<T> && !std::is_enum_v<T>)
    void Read(T* buf, size_t size) const = delete;

    /**
     * Reads structures of whole numbers, whose bits stay as they are.
     */
    template <class T>
    void ReadWithoutFloats(
      T* out,
      std::size_t count
    ) const
    {
      static_assert(platform::kNoFloats<T>, "say beside the structure that it holds no float: platform::kNoFloats");
      static_assert(std::is_trivially_copyable_v<T>);
      Read(static_cast<void*>(out), sizeof(T) * count);
    }

    template <class T>
    void ReadWithoutFloats(
      T& out
    ) const
    {
      ReadWithoutFloats(std::addressof(out), 1u);
    }

    /**
     * Reads one 32-bit integer into `outValue`, using stream fast-path bytes
     * when available and throwing `PrematureEOF` on short reads.
     */
    int* ReadInt(int* outValue) const;

    /**
     * Reads one 32-bit integer and returns it by value via `ReadInt`.
     */
    [[nodiscard]] int ReadInt32() const;

    /**
     * Reads one byte from stream input and returns it as unsigned char.
     */
    [[nodiscard]] std::uint8_t ReadChar() const;

    /**
     * Reads one NUL-terminated string from stream bytes.
     */
    void ReadString(fa::string* out) const;

    /**
     * Reads one 32-bit length-prefixed byte string into legacy string storage.
     */
    void ReadLengthPrefixedString(fa::string* out) const;

    /**
     * Read exactly sizeof(T) bytes into T's object storage.
     *
     * Added in our engine implementation (https://github.com/Draiget/scfa-re/issues/978): files and orders hold floats
     * as a PC does, so a float comes through its gate here. A structure of floats alone takes ReadFloats, one
     * of whole numbers ReadWithoutFloats, a mixed one goes field by field.
     */
    template <class T>
      requires(std::is_arithmetic_v<T> || std::is_enum_v<T>)
    void ReadExact(
      T& out
    ) const
    {
      Read(static_cast<void*>(std::addressof(out)), sizeof(T));
      // Not a call that does nothing: a 32-bit Debug build returns a float on the x87, which makes a signalling NaN
      // quiet.
      if constexpr (std::is_floating_point_v<T> && platform::kNanSignDiffers) {
        out = platform::NanFromPc(out);
      }
    }

    /**
     * Reads a structure that holds floats alone, as a PC wrote it.
     */
    template <class Floats>
    [[nodiscard]] Floats ReadFloats() const
    {
      Floats value{};
      Read(static_cast<void*>(std::addressof(value)), sizeof(value));
      return platform::NansFromPc(value);
    }

    /**
     * Read exactly count * sizeof(T) bytes into a contiguous array.
     */
    template <class T>
    void ReadExactArray(
      T* out,
      std::size_t count
    ) const
    {
      static_assert(std::is_integral_v<T> || std::is_enum_v<T> || std::is_floating_point_v<T>);
      Read(static_cast<void*>(out), sizeof(T) * count);
      if constexpr (std::is_floating_point_v<T> && platform::kNanSignDiffers) {
        for (std::size_t i = 0; i < count; ++i) {
          out[i] = platform::NanFromPc(out[i]);
        }
      }
    }

    /**
     * Read into std::array<T, N>.
     */
    template <class T, std::size_t N>
    void ReadExact(
      std::array<T, N>& arr
    ) const
    {
      ReadExactArray(arr.data(), N);
    }

    /**
     * Reads one `T` by value.
     */
    template <class T>
    T ReadExact() const
    {
      T v{};
      ReadExact(v);
      return v;
    }

    [[nodiscard]]
    const Stream* stream() const noexcept
    {
      return mStream;
    }
    Stream* stream() noexcept
    {
      return mStream;
    }

  private:
    Stream* mStream = nullptr;
    [[maybe_unused]] uint32_t mPort = 0;
  };
} // namespace scfa
