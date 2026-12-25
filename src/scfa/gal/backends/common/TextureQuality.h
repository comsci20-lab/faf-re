// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace scfa::gal::imaging
{
  /**
   * How many top mip levels texture quality drops from this file, as the original's D3DX9 load does. The 2D call passes
   * D3DX_SKIP_DDS_MIP_LEVELS; cubes and volumes get no skip.
   */
  [[nodiscard]] inline std::uint32_t TextureQualityMipLevels(
    const void* const data,
    const std::size_t bytes,
    const std::uint32_t requestedSkip
  ) noexcept
  {
    if (requestedSkip == 0U || data == nullptr || bytes < 128U) {
      return 0U;
    }
    const auto* const source = static_cast<const std::uint8_t*>(data);
    const auto word = [source](const std::size_t offset) {
      std::uint32_t value;
      std::memcpy(&value, source + offset, sizeof(value));
      return value;
    };
    if (word(0U) != 0x20534444U) { // DDS magic
      return 0U;
    }
    // DX10's topology supersedes legacy caps2. Only interpret the extension
    // when the pixel format declares a FourCC and the whole extension exists.
    if (bytes >= 148U && (word(80U) & 0x4U) != 0U && word(84U) == 0x30315844U) {
      const std::uint32_t dimension = word(132U);
      const std::uint32_t miscFlags = word(136U);
      if (dimension == 4U || (miscFlags & 0x4U) != 0U) {
        return 0U;
      }
    } else if ((word(112U) & (0x200U | 0x200000U)) != 0U) {
      // Avoid stricter header validation than D3DX: it owns format validation.
      return 0U;
    }
    const std::uint32_t levels = (word(8U) & 0x20000U) != 0U ? word(28U) : 1U; // DDSD_MIPMAPCOUNT
    return levels > 1U ? std::min(requestedSkip, levels - 1U) : 0U;
  }
} // namespace scfa::gal::imaging
