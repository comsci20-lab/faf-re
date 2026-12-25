// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

namespace moho::lights
{
  struct Rgba8Image;
}

namespace moho::lighting
{
  /**
   * Added in our engine implementation (`ren_ModernLighting`, docs/graphics/MODERN_LIGHTING.md): the sky's light on
   * level ground from an environment cube map: the cosine-weighted mean of the upper half of the cube, each texel
   * decoded to linear light (power 2.2) and weighted by its solid angle. That is the light a white, level surface sends
   * back, the value the modern lighting adds to the ground's shadow side (the ground's effect has no cube of its own to
   * sample). Pure: a DDS file's bytes in, the colour out; false for a file that is not a cube map this reader decodes.
   */
  bool SkyIrradianceFromCube(const std::uint8_t* data, std::size_t size, float (&out)[3]);

  /**
   * Added in our engine implementation (`ren_ModernGroundBounce`, docs/graphics/MODERN_LIGHTING.md): the colour of a
   * map's ground as its preview picture shows it, the mean of the land's texels in linear light (power 2.2); texels
   * that read as water (blue well above red and green) are left out. Pure: false when no texel is land.
   */
  bool MapGroundColourFromImage(const lights::Rgba8Image& image, float (&out)[3]);

  /**
   * Added in our engine implementation: the light the ground throws up onto units (rgb, linear, before exposure; w the
   * share of it that replaces the environment's floor). `groundColour` is the preview's colour as shown, so it is
   * divided by the exposure; `snow` (0..1) turns it toward snow white; `strength` scales it. w is 0 when not `known`.
   */
  void GroundBounceLight(
    const float (&groundColour)[3],
    bool known,
    float snow,
    float exposure,
    float strength,
    float (&out)[4]
  );
} // namespace moho::lighting
