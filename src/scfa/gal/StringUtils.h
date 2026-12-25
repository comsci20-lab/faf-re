// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "legacy/containers/String.h"

namespace scfa::gal
{
  /**
   * Length-bounded byte comparison of two strings, like `memcmp` but normalized
   * to `-1`/`0`/`+1` instead of negative/zero/positive.
   */
  [[nodiscard]] int STR_Compare(const char* lhs, const char* rhs, std::size_t length) noexcept;

  /**
   * Scans a contiguous `fa::string` range and returns the first entry that
   * exactly matches `*search`; returns `end` when not found.
   */
  [[nodiscard]] fa::string* STR_FindInRange(fa::string* start, fa::string* end, const char* const* search) noexcept;
} // namespace scfa::gal
