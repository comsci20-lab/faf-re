// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "online/FafMatchmaker.h"

#include <algorithm>
#include <cmath>
#include <functional>

namespace scfa::online
{
  std::vector<int> ReadSearchRatings(
    const JsonNode& queue
  )
  {
    // The lobby puts each range around the TrueSkill mean; the rating that players know is three deviations lower,
    // about 300 for somebody who plays (as the replay search takes it).
    constexpr double kMeanToRating = 300.0;
    constexpr std::size_t kMostSearches = 500;
    std::vector<int> ratings;
    // Two lists of the same searches, a wide and a narrow range for each: the middle is the same.
    for (const char* const key : {"boundary_80s", "boundary_75s"}) {
      const JsonNode* const ranges = queue.Get(key);
      if (ranges == nullptr || ranges->kind != JsonNode::Kind::Array) {
        continue;
      }
      for (const JsonNode& range : ranges->items) {
        if (
          range.kind != JsonNode::Kind::Array || range.items.size() != 2 ||
          range.items[0].kind != JsonNode::Kind::Number || range.items[1].kind != JsonNode::Kind::Number
        ) {
          continue;
        }
        const double rating = (range.items[0].number + range.items[1].number) / 2.0 - kMeanToRating;
        if (std::isfinite(rating) && std::abs(rating) < 10000.0 && ratings.size() < kMostSearches) {
          ratings.push_back(static_cast<int>(std::lround(rating / 10.0)) * 10);
        }
      }
      if (!ratings.empty()) {
        break;
      }
    }
    std::ranges::sort(ratings, std::greater<>());
    return ratings;
  }
} // namespace scfa::online
