// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

#include "remote/client/PredictRoute.h"

namespace moho
{
  class STIMap;
}

// Added in our engine implementation, server mode (issue #795): the route a server-mode client guesses for one of its
// own units when the player orders it (PredictRoute.h), over what this client knows: the map's blocking terrain, slopes
// and water (the sim's mobile test), and the structures it holds, each taking the layers its footprint takes at the
// cells the sim gives it. A structure stops a unit as the sim's occupancy filter does: at the unit's origin cell, by
// layer. The game client's driver and the server probe (tools/server-probe, `--predict`) both guess with it.

namespace scfa::remote::client
{
  class CSyncRebuilder;

  class COwnRouteGuesser
  {
  public:
    /**
     * The route for own unit `id` from (fromX, fromZ) to (toX, toZ) over `map` and the structures `rebuilder` holds as
     * of view `viewStamp` (a new stamp takes them again). None: the unit isn't held, so no guess was made.
     */
    std::optional<ERouteResult> Guess(
      const moho::STIMap& map,
      const CSyncRebuilder& rebuilder,
      std::uint64_t viewStamp,
      std::uint32_t id,
      float fromX,
      float fromZ,
      float toX,
      float toZ,
      std::vector<std::array<float, 2>>& corners
    );

    /** Guesses by result (`ERouteResult`), and the time they took, all told. */
    [[nodiscard]] const std::array<std::uint64_t, 5>& Counts() const noexcept
    {
      return mCounts;
    }
    [[nodiscard]] double Milliseconds() const noexcept
    {
      return mMilliseconds;
    }

  private:
    // The cells the structures held stand on (z * width + x) and the layers they take there: 1 terrain, 2 water.
    std::unordered_map<std::uint32_t, std::uint8_t> mStructureCells;
    std::int32_t mWidth = 0;
    std::int32_t mHeight = 0;
    std::uint64_t mStamp = 0;
    bool mTaken = false;
    // Each footprint's answers per cell asked (true: free), as of the same view: a group's units ask the same cells.
    std::unordered_map<std::uint64_t, std::unordered_map<std::uint32_t, bool>> mPassCache;
    std::array<std::uint64_t, 5> mCounts{};
    double mMilliseconds = 0.0;
  };
} // namespace scfa::remote::client
