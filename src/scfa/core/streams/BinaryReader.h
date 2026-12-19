// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once
#include <array>
#include <memory>
#include <stdexcept>

#include "legacy/containers/String.h"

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
     */
    template <class T>
    void ReadExact(
      T& out
    ) const
    {
      Read(std::addressof(out), sizeof(T));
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
      Read(out, sizeof(T) * count);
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
