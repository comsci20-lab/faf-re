// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (ui_TexturePrefetch): the image list's text, apart from the engine so the unit
// tests build it alone.
#include "moho/render/textures/UiTexturePrefetch.h"

#include <algorithm>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

namespace moho::ui_texture_prefetch
{
  ImageList ParseList(
    const std::string_view text
  )
  {
    ImageList list;
    std::unordered_set<std::string_view> seen;
    std::size_t begin = 0U;
    while (begin < text.size() && list.size() < kListLimit) { // a file grown by hand still queues at most that
      std::size_t end = text.find('\n', begin);
      if (end == std::string_view::npos) {
        end = text.size();
      }
      std::string_view line = text.substr(begin, end - begin);
      begin = end + 1U;
      if (!line.empty() && line.back() == '\r') {
        line.remove_suffix(1U);
      }
      const std::size_t space = line.find(' ');
      if (
        space == 0U || space > 3U || space == std::string_view::npos || space + 1U >= line.size() ||
        line[space + 1U] != '/'
      ) {
        continue;
      }
      int games = 0;
      bool digits = true;
      for (std::size_t index = 0U; index < space; ++index) {
        digits = digits && line[index] >= '0' && line[index] <= '9';
        games = (games * 10) + (line[index] - '0');
      }
      const std::string_view image = line.substr(space + 1U);
      if (digits && games < kKeepGames && seen.insert(image).second) {
        list.emplace_back(std::string(image), games);
      }
    }
    return list;
  }

  std::string NextList(
    const ImageList& previous,
    const std::vector<std::string>& recorded,
    const std::size_t limit
  )
  {
    const std::unordered_set<std::string_view> loaded(recorded.begin(), recorded.end());
    ImageList lines;
    lines.reserve(recorded.size() + previous.size());
    for (const std::string& image : recorded) {
      lines.emplace_back(image, 0);
    }
    ImageList older;
    for (const auto& [image, games] : previous) {
      if (!loaded.contains(image) && games + 1 < kKeepGames) {
        older.emplace_back(image, games + 1);
      }
    }
    std::stable_sort(older.begin(), older.end(), [](const auto& a, const auto& b) {
      return a.second < b.second;
    });
    lines.insert(lines.end(), older.begin(), older.end());
    if (lines.size() > limit) {
      lines.resize(limit);
    }
    std::string text;
    for (const auto& [image, games] : lines) {
      text += std::to_string(games);
      text += ' ';
      text += image;
      text += '\n';
    }
    return text;
  }
} // namespace moho::ui_texture_prefetch
