// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

#include "legacy/containers/String.h" // fa::string

namespace scfa
{
  struct MD5Digest
  {
    /**
     * Raw 128-bit digest as 4 little-endian 32-bit words.
     */
    uint32_t vals[4];

    /**
     * Compare with another digest (pointer semantics to match original ABI).
     */
    bool operator!=(MD5Digest* rhs) const;

    /**
     * Convert digest to 32-character lowercase hexadecimal string.
     */
    [[nodiscard]] fa::string ToString() const;
  };

  struct MD5Block
  {
    /**
     * 56 data bytes of the MD5 64-byte block (last 8 for length).
     */
    uint8_t vals[56];
    /**
     * Bit length (little-endian) stored in the last 8 bytes of a block.
     */
    int64_t size;
  };

  struct MD5Context
  {
    /**
     * Current digest state (A,B,C,D).
     */
    MD5Digest digest;
    /**
     * Current working 64-byte block buffer.
     */
    MD5Block block;
    /**
     * Current position inside block [0..63].
     */
    uint32_t pos;

    /**
     * Total number of bytes fed into the context.
     */
    int64_t size;

    /**
     * Update with a std::string.
     */
    void Update(const std::string& s);

    /**
     * Reset context to MD5 initial vector.
     */
    void Reset();

    /**
     * Round function F (choice) used in round 1.
     */
    [[nodiscard]]
    static int RoundFunc1(
      const int b,
      const int c,
      const int d
    )
    {
      return (b & c) | (d & ~b);
    }

    /**
     * One step of round 1.
     */
    int Round1(
      const int v,
      const int a,
      int b,
      const int c,
      const int d,
      const int h,
      const char s
    ) const
    {
      return b + rol32i(v + a + RoundFunc1(b, c, d) + h, static_cast<int>(s));
    }

    /**
     * Round function G used in round 2.
     */
    int RoundFunc2(
      const int b,
      const int c,
      const int d
    ) const
    {
      return (b & d) | (c & ~d);
    }

    /**
     * One step of round 2.
     */
    int Round2(
      const int v,
      const int a,
      int b,
      const int c,
      const int d,
      const int h,
      const char s
    ) const
    {
      return b + rol32i(v + a + RoundFunc2(b, c, d) + h, static_cast<int>(s));
    }

    /**
     * Round function H used in round 3.
     */
    int RoundFunc3(
      const int b,
      const int c,
      const int d
    ) const
    {
      return b ^ c ^ d;
    }

    /**
     * One step of round 3.
     */
    int Round3(
      const int v,
      const int a,
      int b,
      const int c,
      const int d,
      const int h,
      const char s
    ) const
    {
      return b + rol32i(v + a + RoundFunc3(b, c, d) + h, static_cast<int>(s));
    }

    /**
     * Round function I used in round 4.
     */
    int RoundFunc4(
      const int b,
      const int c,
      const int d
    ) const
    {
      return c ^ (b | ~d);
    }

    /**
     * One step of round 4.
     */
    int Round4(
      const int v,
      const int a,
      int b,
      const int c,
      const int d,
      const int h,
      const char s
    ) const
    {
      return b + rol32i(v + a + RoundFunc4(b, c, d) + h, static_cast<int>(s));
    }

    /**
     * Process one 64-byte block pointed by src; updates 'out' state in place.
     */
    static void ProcessBlock(MD5Digest& out, const void* src);

    /**
     * Finalize into a digest without mutating the context (uses a copy).
     */
    MD5Digest Digest() const;

    /**
     * Streams one raw byte range into MD5 block lanes and processes full
     * 64-byte chunks as they become available.
     */
    void Update(const void* ptr, size_t len);

  private:
    /**
     * Portable 32-bit left rotate for signed int parameters.
     */
    static int rol32i(
      const int x,
      const int s
    ) noexcept
    {
      const uint32_t u = static_cast<uint32_t>(x);
      const uint32_t n = static_cast<uint32_t>(s) & 31u;
      return static_cast<int>((u << n) | (u >> ((32u - n) & 31u)));
    }
  };

  /**
   * Hash a single 32-bit value with salt (implementation elsewhere).
   */
  unsigned int HashDword /*guess*/ (unsigned int dat, unsigned int salt);

  /**
   * Hash an arbitrary byte buffer with salt (implementation elsewhere).
   */
  unsigned int HashBytes(const void* dat, size_t size, unsigned int salt);

  /**
   * Hash a std::string with salt (implementation elsewhere).
   */
  unsigned int Hash(const std::string& dat, unsigned int salt);

  /// Added in our engine implementation: `MD5Context::ProcessBlock` runs unrolled (true) or as
  /// the table-driven loop. Same digest either way; the `sim_MD5Unrolled` console variable
  /// (registered in Sim.cpp).
  extern bool md5_UnrolledBlocks;

  // MD5 works on 64-byte blocks; the last 8 bytes of the final block hold the message length.
  static_assert(sizeof(MD5Digest) == 16, "MD5Digest must be 16 bytes");
  static_assert(offsetof(MD5Block, size) == 56, "MD5Block.size must be at +56");
  static_assert(sizeof(MD5Block) == 64, "MD5Block must be 64 bytes");
} // namespace scfa
