// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition (#1159): what LLVM's library for Windows on ARM64 lacks.

#include <bit>
#include <cstdint>

/**
 * The leading zeros of a 128-bit number that is not 0. LLVM's __floatuntidf, which turns such a number into a double
 * for the software x87, calls it, and clang_rt.builtins-aarch64.lib has the one without the other. `used`: only that
 * library calls it, and the linker brings the library in after it has thrown away what nobody calls.
 */
extern "C" [[gnu::used]] int __clzti2(
  const __int128 value
)
{
  const auto bits = static_cast<unsigned __int128>(value);
  const auto high = static_cast<std::uint64_t>(bits >> 64);
  return high != 0 ? std::countl_zero(high) : 64 + std::countl_zero(static_cast<std::uint64_t>(bits));
}
