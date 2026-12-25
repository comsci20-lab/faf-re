// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cctype>
#include <cstdint>
#include <string>
#include <string_view>

namespace moho
{
  /**
   * Added in our engine implementation: which strata (bit k: the stratum of mask byte k, the first mask's red to the
   * second's alpha) a terrain shader reads through saturate(2m - 1) rather than as stored (FAF's effects/terrain.fx).
   */
  [[nodiscard]] inline std::uint8_t TERRAIN_RemappedStrata(
    const std::string_view shader
  )
  {
    std::string name(shader);
    for (char& c : name) {
      c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    // The original shaders read every mask through saturate(2m - 1); the numbered ones pass a `halfRange` flag to their
    // pixel shader, set exactly when the name's middle digit is 5 (Terrain050, Terrain151, Terrain252B ...), and the
    // 1xx / 2xx shaders leave stratum 8 (the second mask's alpha, their roughness multiplier) out of it; Terrain301
    // passes it set; the PBR terrain shader reads the masks as they are.
    if (name == "terrainpbr") {
      return 0;
    }
    if (name == "terrain301") {
      return 0xFF;
    }
    if (
      name.size() >= 10 && name.starts_with("terrain") && std::isdigit(static_cast<unsigned char>(name[7])) != 0 &&
      std::isdigit(static_cast<unsigned char>(name[8])) != 0 && std::isdigit(static_cast<unsigned char>(name[9])) != 0
    ) {
      if (name[8] != '5') {
        return 0; // full range
      }
      return name[7] == '1' || name[7] == '2' ? std::uint8_t{0x7F} : std::uint8_t{0xFF};
    }
    return 0xFF; // TTerrain, TTerrainXP, TTerrainGlow, TTerrainXPExt, and a shader the table doesn't know
  }

  /**
   * Added in our engine implementation: whether a terrain shader draws the eighth stratum as a layer. The numbered 1xx
   * and 2xx shaders read the second mask's alpha as a roughness multiplier instead.
   */
  [[nodiscard]] inline bool TERRAIN_EighthStratumIsLayer(
    const std::string_view shader
  )
  {
    std::string name(shader);
    for (char& c : name) {
      c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    const bool numbered = name.size() >= 10 && name.starts_with("terrain") &&
      std::isdigit(static_cast<unsigned char>(name[7])) != 0 &&
      std::isdigit(static_cast<unsigned char>(name[8])) != 0 && std::isdigit(static_cast<unsigned char>(name[9])) != 0;
    return !(numbered && (name[7] == '1' || name[7] == '2'));
  }
  /**
   * Added in our engine implementation: whether a terrain shader blends strata 5-8 by the second mask. The two original
   * shaders draw the lower layer, four strata and the upper layer only; what a map's second mask holds is not drawn.
   */
  [[nodiscard]] inline bool TERRAIN_BlendsSecondMask(
    const std::string_view shader
  )
  {
    std::string name(shader);
    for (char& c : name) {
      c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return name != "tterrain" && name != "tterrainglow";
  }
} // namespace moho
