// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation.

#include <cstdint>
#include <span>

#include <d3d11.h>

namespace scfa::gal::d3d11
{
  /**
   * Number of gal vertex formats: the shipped `VertexFormatD3D10.cpp` accepts 0..23, and the engine adds 24
   * (`kPackedWideUvHardwareVertexFormat`) and 25 (`kParticleVerticesFormat`).
   */
  inline constexpr std::uint32_t kVertexFormatCount = 26U;

  /**
   * The input-layout elements of gal vertex format `format`, numbered as the engine and the D3D9 backend number them:
   * the D3D10 backend's tables for 0..16 - in D3D10's element forms, which the D3D10-dialect shaders expect.
   */
  [[nodiscard]] std::span<const D3D11_INPUT_ELEMENT_DESC> VertexLayoutElements(std::uint32_t format);
} // namespace scfa::gal::d3d11
