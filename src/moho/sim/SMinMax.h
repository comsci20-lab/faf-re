// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include <cstdint>

namespace moho
{
  template <typename T>
  struct SMinMax
  {
    T min{};
    T max{};
  };

  SCFA_LAYOUT_ASSERT(sizeof(SMinMax<std::uint16_t>) == 0x4, "SMinMax<uint16_t> size must be 0x4");
  SCFA_LAYOUT_ASSERT(sizeof(SMinMax<std::uint32_t>) == 0x8, "SMinMax<uint32_t> size must be 0x8");
  SCFA_LAYOUT_ASSERT(sizeof(SMinMax<float>) == 0x8, "SMinMax<float> size must be 0x8");
} // namespace moho
