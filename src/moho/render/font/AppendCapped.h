// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cstddef>
#include <span>
#include <vector>

namespace moho
{
  /**
   * Added in our engine implementation: appends `items` (at most `cap` of them) to `pending` in at most two copies,
   * calling `flush` (which empties `pending`) at the same item as appending one at a time with a flush before any
   * append that finds `cap` items pending.
   */
  template <class T, class Flush>
  void AppendCapped(
    std::vector<T>& pending,
    const std::span<const T> items,
    const std::size_t cap,
    Flush&& flush
  )
  {
    auto from = items.begin();
    if (!items.empty() && pending.size() + items.size() > cap) {
      const auto room = static_cast<std::ptrdiff_t>(cap - std::min(pending.size(), cap));
      pending.insert(pending.end(), from, from + room);
      from += room;
      flush();
    }
    pending.insert(pending.end(), from, items.end());
  }
} // namespace moho
