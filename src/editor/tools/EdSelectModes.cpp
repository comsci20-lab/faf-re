// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "editor/tools/EdSelectModes.h"

#include <set>

namespace scfa::editor
{
  const char* SelectModeName(
    const SelectMode mode
  )
  {
    switch (mode) {
    case SelectMode::All:
      return "all";
    case SelectMode::None:
      return "none";
    case SelectMode::Invert:
      return "invert";
    default:
      return "same type";
    }
  }

  std::vector<std::size_t> SelectByMode(
    const std::vector<std::string>& keys,
    const std::vector<bool>& selectable,
    const std::vector<std::size_t>& selected,
    const SelectMode mode
  )
  {
    const auto canPick = [&](const std::size_t i) {
      return i < selectable.size() ? selectable[i] : true;
    };
    std::vector<std::size_t> out;
    if (mode == SelectMode::None) {
      return out;
    }
    const std::set<std::size_t> now(selected.begin(), selected.end());
    std::set<std::string> types;
    for (const std::size_t i : selected) {
      if (i < keys.size()) {
        types.insert(keys[i]);
      }
    }
    for (std::size_t i = 0; i < keys.size(); ++i) {
      if (!canPick(i)) {
        continue;
      }
      const bool take = mode == SelectMode::All ? true
        : mode == SelectMode::Invert            ? !now.contains(i)
                                                : types.contains(keys[i]);
      if (take) {
        out.push_back(i);
      }
    }
    return out;
  }
} // namespace scfa::editor
