// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstdint>

#include "scfa/core/algorithms/MD5.h"

namespace moho
{
  struct SDesyncInfo
  {
    /**
     * Initializes one desync entry from beat/army metadata and both checksum
     * digest payloads.
     */
    SDesyncInfo(std::int32_t beat, std::int32_t army, const scfa::MD5Digest& hash1, const scfa::MD5Digest& hash2);

    SDesyncInfo() = default;

    int32_t beat;
    int32_t army;
    scfa::MD5Digest hash1;
    scfa::MD5Digest hash2;
  };
} // namespace moho
