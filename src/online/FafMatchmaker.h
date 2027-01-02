// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation (the launcher's Matchmaker page): who searches in a matchmaker queue, as far as
// FAF's lobby tells it. It gives no names, only the range of ratings that each search would be matched with.

#include <vector>

#include "online/Json.h"

namespace scfa::online
{
  /**
   * The ratings of the searches in one queue of a `matchmaker_info` message, highest first, one for each search (a
   * party searches as one): about what the game shows as the rating, to the ten.
   */
  [[nodiscard]] std::vector<int> ReadSearchRatings(const JsonNode& queue);
} // namespace scfa::online
