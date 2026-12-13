// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

// Engine addition (issue #566): which graphics card a renderer draws on, from the cards it can see and the
// player's choice (gpg::gal::AdapterChoice: the `/adapter` switch or the Graphics card option). One rule for
// Vulkan and DXGI, without a device, so tests/gal/AdapterPickTests.cpp checks it.

#include <cstddef>
#include <string>
#include <vector>

namespace gpg::gal
{
  /** One card as a renderer lists it. */
  struct AdapterCandidate
  {
    std::string name;
    bool discrete = false; // a card of its own, not one built into the processor
    bool usable = true;    // can draw to the game's window
  };

  struct AdapterPick
  {
    int index = -1;           // into the candidates; -1 when none is usable
    bool nameMissing = false; // a card was named and none usable has that name
  };

  /**
   * `byIndex`: the candidate at `index` when it is usable (the `/adapter` switch). Otherwise the first usable
   * candidate named `name`, when `name` is not empty. Otherwise the first usable discrete candidate when
   * `preferDiscrete`, then the first usable one.
   */
  [[nodiscard]] inline AdapterPick PickAdapter(
    const std::vector<AdapterCandidate>& candidates,
    const bool byIndex,
    const int index,
    const std::string& name,
    const bool preferDiscrete
  )
  {
    AdapterPick pick;
    const int count = static_cast<int>(candidates.size());
    if (byIndex && index >= 0 && index < count && candidates[static_cast<std::size_t>(index)].usable) {
      pick.index = index;
      return pick;
    }
    if (!byIndex && !name.empty()) {
      for (int at = 0; at < count; ++at) {
        const AdapterCandidate& candidate = candidates[static_cast<std::size_t>(at)];
        if (candidate.usable && candidate.name == name) {
          pick.index = at;
          return pick;
        }
      }
      pick.nameMissing = true;
    }
    for (int pass = preferDiscrete ? 0 : 1; pass < 2; ++pass) {
      for (int at = 0; at < count; ++at) {
        const AdapterCandidate& candidate = candidates[static_cast<std::size_t>(at)];
        if (candidate.usable && (pass == 1 || candidate.discrete)) {
          pick.index = at;
          return pick;
        }
      }
    }
    return pick;
  }
} // namespace gpg::gal
