// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>
#include <cstdint>

namespace moho::lighting
{
  /**
   * Added in our engine implementation (`ren_ModernLighting`, docs/MODERN_LIGHTING.md): the sky's light on level
   * ground from an environment cube map: the cosine-weighted mean of the upper half of the cube, each texel decoded to
   * linear light (power 2.2) and weighted by its solid angle. That is the light a white, level surface sends back, the
   * value the modern lighting adds to the ground's shadow side (the ground's effect has no cube of its own to sample).
   * Pure: a DDS file's bytes in, the colour out; false for a file that is not a cube map this reader decodes.
   */
  bool SkyIrradianceFromCube(const std::uint8_t* data, std::size_t size, float (&out)[3]);
} // namespace moho::lighting
