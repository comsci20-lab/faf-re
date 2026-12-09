// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

// Engine addition, not in the shipped binary.
//
// `ren_EnvPrefilter` (#512): the map's environment cubes, with their mip levels filtered for the GGX lobe FAF's
// `mesh.fx` reads them for. Its `PBR()` samples the cube with `texCUBEgrad` at a gradient of 2^(roughness * 10) / 256,
// so the mip it lands on is roughness * 10 + log2(size / 256); it reads the diffuse sky light at the mip of a gradient
// of 2^5 / 256 (the shader's comment: "This should be convolved into a proper irradiance map, but we will settle for
// lod 5 for now"). The shipped cubes' mips are box-filtered copies, so rough metal showed a sharp sky. Here each mip
// below the top is the GGX-filtered sky for the roughness that mip stands for (importance-sampled from a box pyramid
// of the top level, the source mip picked by the sample's footprint), and the diffuse mip holds the cosine-filtered
// irradiance. The shader's text is unchanged. Built on the CPU at map load, one thread per face.

#include <cstdint>
#include <vector>

namespace moho
{
  extern int ren_EnvPrefilter;

  /**
   * The cube at the virtual path `path`, pre-filtered, as the bytes of an RGBA8 cube DDS with a full mip chain.
   * False (and `out` empty) when the file is missing, isn't a cube, or can't be decoded.
   */
  [[nodiscard]] bool ENV_PrefilterCube(const char* path, std::vector<std::uint8_t>& out);
} // namespace moho
