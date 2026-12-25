// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <span>

namespace moho
{
  struct SSyncData;
}

namespace scfa::headless
{
  /**
   * Added in our engine implementation (plan N4, WP16.1): a digest of what the sim published in one beat, independent
   * of `sim_ChecksumPeriod` and never touching the sim's checksum context: creations, every entity and unit update.
   */
  [[nodiscard]] std::uint64_t DigestPublishedState(const moho::SSyncData& packet);

  /**
   * Added in our engine implementation: a digest of one Lua value as `LuaObject::ToByteStream` encodes it, equal for
   * equal values in any two processes.
   */
  [[nodiscard]] std::uint64_t DigestSyncValue(std::span<const std::uint8_t> bytes);
} // namespace scfa::headless
