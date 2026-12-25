// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/tools/EdGroundKind.h"

#include <array>
#include <functional>
#include <string>
#include <vector>

namespace scfa::editor
{
  /**
   * Texture sets (FAF Studio's texsets.lua): ready-made choices of terrain textures by kind of ground, so a map gets a
   * look in one step. A set names, for the base layer, the Upper layer and each of the eight kinds, candidate paths in
   * the game data (the first that exists is used).
   */
  struct TextureTheme
  {
    const char* id;
    const char* label;
    float size; // the tile when a texture can't be read
    std::vector<const char*> base;
    std::vector<const char*> upper;
    std::array<std::vector<const char*>, 9> kinds; // by GroundKind
  };
  [[nodiscard]] const std::vector<TextureTheme>& TextureThemes();

  /**
   * The painted layer of every kind for a shader (0: the shader has no layer for it): the standard 8 layers (grass 1,
   * rock 2, sand 3, dirt 4, wet 5, high rock 6, dark rock 7, snow 8); 7 layers without dark rock, snow on 7.
   */
  [[nodiscard]] std::array<int, 9> ThemeLayout(int painted, bool biplanar);

  struct ThemeSlot
  {
    int slot = 0; // 0 base, 1..8 painted, 9 Upper
    GroundKind kind = GroundKind::Unknown;
    std::string albedo;
    float size = 0.0f;
  };

  /**
   * What a theme gives the layers: the base, each kind's layer in the layout, and the Upper layer when the shader draws
   * it as an overlay (`upperOverlay`).
   */
  [[nodiscard]] std::vector<ThemeSlot> ThemeSlots(
    const TextureTheme& theme,
    int painted,
    bool biplanar,
    bool upperOverlay,
    const std::function<bool(const std::string&)>& exists,
    const std::function<int(const std::string&)>& pixels
  );
} // namespace scfa::editor
