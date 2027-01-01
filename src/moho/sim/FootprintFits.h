// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "moho/sim/SFootprint.h"
#include "scfa/core/containers/Rect2.h"

namespace moho
{
  class CHeightField;
  class COGrid;

  /**
   * Added in our engine implementation (sim_FormationSlotTable): where on the map a footprint fits
   * (`OCCUPY_FootprintFits` with `OC_ANY` leaves it a layer), as bits, for the tiles of 32 by 32 cells that were asked
   * for. A tile is worked out when it is first read, and again after its ground changed. Sim thread only.
   */
  class CFootprintFits
  {
  public:
    static constexpr std::int32_t kSide = 32;   // cells of a tile's side
    static constexpr std::int32_t kMargin = 64; // cells around the map that can be asked for; nothing fits there
    static constexpr std::int32_t kLongestSide = 31;

    /**
     * Reads `rows` rows of `count` cells (at most 64) from (`x`, `z`): bit n of a row is the cell `x` + n. False when
     * the table can't answer, or with `knownOnly` when a tile would have to be worked out.
     */
    [[nodiscard]] bool Read(
      const COGrid& grid,
      const SFootprint& footprint,
      std::int32_t x,
      std::int32_t z,
      std::uint32_t count,
      std::uint32_t rows,
      std::uint64_t* fits,
      bool knownOnly
    );

    /**
     * Structures came to or left `cells`: forgets the tiles with a place that touches them.
     */
    void Forget(const scfa::Rect2i& cells);

    void ForgetAll() noexcept;

    /**
     * How many tiles were worked out since the start.
     */
    [[nodiscard]] std::uint64_t Filled() const noexcept
    {
      return mFilled;
    }

  private:
    using Tile = std::array<std::uint32_t, kSide>;

    struct SShape
    {
      SFootprint footprint;
      std::vector<std::uint32_t> tiles; // by place: 0, or one more than the index in mTiles
    };

    /**
     * What the tiles were worked out from, but for the structures.
     */
    struct SGround
    {
      const CHeightField* field = nullptr;
      std::uint64_t heights = 0u;
      std::uint32_t types = 0u;
      std::int32_t width = 0;
      std::int32_t height = 0;
      float water = 0.0f;

      [[nodiscard]] bool operator==(const SGround&) const = default;
    };

    [[nodiscard]] SShape& ShapeOf(const SFootprint& footprint);

    SGround mGround;
    std::int32_t mTilesX = 0;
    std::int32_t mTilesZ = 0;
    std::vector<SShape> mShapes;
    std::vector<Tile> mTiles;
    std::vector<std::uint32_t> mFree;
    std::uint64_t mFilled = 0u;
  };

  /**
   * Added in our engine implementation: the cells of a tile of `CFootprintFits` from (`x`, `z`) on which `footprint`
   * fits. For maps without water bodies and sides of 1 to 31 cells.
   */
  void OCCUPY_FitCells(
    const SFootprint& footprint,
    const COGrid& grid,
    std::int32_t x,
    std::int32_t z,
    std::array<std::uint32_t, CFootprintFits::kSide>& fits
  );
} // namespace moho
