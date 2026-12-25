// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

namespace moho
{
  enum DXTFormat : std::uint32_t
  {
    DXTFormat_DXT1 = 1,
    DXTFormat_DXT2 = 2,
    DXTFormat_DXT3 = 3,
    DXTFormat_DXT4 = 4,
    DXTFormat_DXT5 = 5,
  };

  /**
   * Encodes a 4x4 alpha block into DXT5 alpha payload using caller-provided
   * horizontal and vertical byte strides.
   */
  [[nodiscard]] std::uint64_t
  DXT_EncodeAlphaBlock(const std::uint8_t* source, int horizontalStride, int verticalStride);

  /**
   * Encodes a contiguous 4x4 green-channel block into DXT1-style color payload.
   */
  [[nodiscard]] std::uint64_t DXT_EncodeGreenBlock(const std::uint8_t* source);

  /**
   * Decodes a 4x4 alpha payload into 16 output alpha bytes.
   */
  void DXT_DecodeAlphaBlock(std::uint64_t alphaBlock, DXTFormat format, std::uint8_t* outAlpha16);

  [[nodiscard]] std::uint8_t DXT_GetTexelAlpha(
    std::uint32_t coordA,
    const std::uint8_t* blocks,
    std::uint32_t coordB,
    std::uint32_t blockStrideBytes
  );
} // namespace moho
