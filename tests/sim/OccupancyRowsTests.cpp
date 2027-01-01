// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Which cells of a path cluster a footprint can stand on, read a row at a time (sim_PathOccupancyRows): the same as
// asked cell by cell, on any ground, water, terrain type, occupation and footprint, also over the map's edge.
// And where a footprint fits, kept in tiles for the units that look for a free place in their formation
// (sim_FormationSlotTable): the same as asked place by place, whatever changes the ground in between.

#include "scfa/core/reflection/Reflection.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <random>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "moho/ai/FormationSlotSearch.h"
#include "moho/path/PathTables.h"
#include "moho/sim/COGrid.h"
#include "moho/sim/FootprintFits.h"
#include "moho/sim/SRuleFootprintsBlueprint.h"
#include "moho/sim/STIMap.h"
#include "moho/sim/Sim.h"
#include "scfa/core/algorithms/Cluster.h"
#include "LoneUnit.h"

namespace
{
  constexpr int kCells = 64;

  struct RowsAsCells : ::testing::Test
  {
    RowsAsCells()
    {
      mSim->mMapData = &mMap;
      mSim->mPathTables = reinterpret_cast<moho::PathTables*>(mPathTables->bytes); // of no map size
      mGrid = std::make_unique<moho::COGrid>(mSim);
    }

    ~RowsAsCells() override
    {
      moho::sim_PathOccupancyRows = true;
    }

    [[nodiscard]] int Pick(
      const int from,
      const int below
    )
    {
      return std::uniform_int_distribution<int>(from, below - 1)(mRandom);
    }

    /**
     * Another ground of `roughness` words, with water, blocking types and structures.
     */
    void NewGround(
      const int roughness
    )
    {
      moho::CHeightField& field = *mMap.mHeightField;
      const int base = Pick(0, 3) == 0 ? 65535 - 2 * roughness : Pick(0, 4000);
      for (int at = 0; at < field.width * field.height; ++at) {
        field.data[at] = static_cast<std::uint16_t>(std::max(0, base + Pick(0, roughness + 1)));
      }
      for (int at = 0; at < mMap.mTerrainType.width * mMap.mTerrainType.height; ++at) {
        mMap.mTerrainType.data[at] = static_cast<std::uint8_t>(Pick(0, 40) == 0 ? 7 : 1);
      }
      mMap.mBlocking[7] = Pick(0, 2) != 0 ? 1u : 0u;
      mMap.mWaterEnabled = Pick(0, 3) != 0 ? 1u : 0u;
      mMap.mWaterElevation = static_cast<float>(base + Pick(-roughness, 2 * roughness + 1)) / 128.0f;
      for (scfa::BitArray2D* const structures : {&mGrid->terrainOccupation, &mGrid->waterOccupation}) {
        structures->FillRect(0, 0, kCells, kCells, false);
        for (int i = 0; i < 12; ++i) {
          structures->FillRect(Pick(0, kCells), Pick(0, kCells), Pick(1, 6), Pick(1, 6), true);
        }
      }
    }

    /**
     * A footprint whose limits lie where this ground has words, so that equality is met as well.
     */
    [[nodiscard]] moho::SNamedFootprint NewFootprint(
      const int roughness
    )
    {
      moho::SNamedFootprint footprint;
      footprint.mSizeX = static_cast<std::uint8_t>(Pick(1, 12));
      footprint.mSizeZ = static_cast<std::uint8_t>(Pick(1, 12));
      footprint.mOccupancyCaps = static_cast<moho::EOccupancyCaps>(Pick(1, 16));
      footprint.mFlags = Pick(0, 4) == 0 ? moho::EFootprintFlags::FPFLAG_IgnoreStructures : moho::EFootprintFlags{};
      footprint.mMaxSlope = Pick(0, 5) == 0 ? 0.0f : static_cast<float>(Pick(0, roughness + 1)) / 128.0f;
      footprint.mMinWaterDepth = static_cast<float>(Pick(-roughness, roughness + 1)) / 128.0f;
      footprint.mMaxWaterDepth = static_cast<float>(Pick(-roughness, roughness + 1)) / 128.0f;
      return footprint;
    }

    std::mt19937 mRandom{7u};
    [[nodiscard]] bool FitsOn(
      const moho::SFootprint& footprint,
      const int x,
      const int z
    ) const
    {
      const moho::SOCellPos cell{static_cast<std::int16_t>(x), static_cast<std::int16_t>(z)};
      return std::to_underlying(moho::OCCUPY_FootprintFits(*mGrid, cell, footprint, moho::EOccupancyCaps::OC_ANY)) !=
        0u;
    }

    /**
     * Changes the ground the way the game does: a structure comes or goes, a rectangle is flattened, a terrain type.
     */
    void ChangeGround()
    {
      const int x = Pick(-3, kCells);
      const int z = Pick(-3, kCells);
      const scfa::Rect2i rect{x, z, x + Pick(1, 9), z + Pick(1, 9)};
      const auto caps = Pick(0, 2) != 0 ? moho::EOccupancyCaps::OC_LAND : moho::EOccupancyCaps::OC_WATER;
      switch (Pick(0, 4)) {
      case 0:
        mGrid->ExecuteOccupy(caps, rect);
        break;
      case 1:
        mGrid->ReleaseOccupy(caps, rect);
        break;
      case 2: {
        const float elevation = static_cast<float>(mMap.mHeightField->data[Pick(0, 4000)]) / 128.0f;
        mMap.mHeightField->SetElevationRect(
          scfa::Rect2i{std::max(x, 0), std::max(z, 0), std::max(x, 0) + 5, std::max(z, 0) + 5}, &elevation
        );
        break;
      }
      default:
        mMap.SetTerrainType(
          static_cast<std::uint32_t>(std::max(x, 0)),
          static_cast<std::uint32_t>(std::max(z, 0)),
          static_cast<std::uint8_t>(Pick(0, 2) != 0 ? 7 : 1)
        );
      }
    }

    struct PathTablesStorage
    {
      alignas(moho::PathTables) std::byte bytes[sizeof(moho::PathTables)]{};
    };
    std::unique_ptr<PathTablesStorage> mPathTables = std::make_unique<PathTablesStorage>();
    std::unique_ptr<scfa::tests::SimStorage> mSimStorage = std::make_unique<scfa::tests::SimStorage>();
    moho::Sim* mSim = reinterpret_cast<moho::Sim*>(mSimStorage->bytes);
    moho::STIMap mMap{static_cast<std::uint32_t>(kCells), static_cast<std::uint32_t>(kCells)};
    std::unique_ptr<moho::COGrid> mGrid;
  };

  TEST_F(
    RowsAsCells,
    AnyGroundAndFootprint
  )
  {
    std::size_t open = 0;
    std::size_t closed = 0;
    for (int round = 0; round < 400; ++round) {
      const int roughness = std::array{0, 3, 60, 900}[static_cast<std::size_t>(round) % 4u];
      NewGround(roughness);
      for (int shape = 0; shape < 6; ++shape) {
        moho::SNamedFootprint footprint = NewFootprint(roughness);
        for (int place = 0; place < 12; ++place) {
          // Mostly the clusters the path tables read, and some over an edge of the map.
          const int x = Pick(0, 4) != 0 ? 8 * Pick(0, kCells / 8) : Pick(-12, kCells + 4);
          const int z = Pick(0, 4) != 0 ? 8 * Pick(0, kCells / 8) : Pick(-12, kCells + 4);
          scfa::HaStar::OccupationData cells{};
          scfa::HaStar::OccupationData rows{};
          moho::sim_PathOccupancyRows = false;
          moho::PATH_ReadOccupancy(*mGrid, footprint, x, z, cells);
          moho::sim_PathOccupancyRows = true;
          moho::PATH_ReadOccupancy(*mGrid, footprint, x, z, rows);
          for (std::size_t row = 0; row < 9u; ++row) {
            ASSERT_EQ(rows.mRows[row], cells.mRows[row])
              << "round " << round << " shape " << shape << " at " << x << "," << z << " row " << row;
            (cells.mRows[row] != 0u ? open : closed) += 1u;
          }
        }
      }
    }
    // Neither answer may be the only one seen.
    EXPECT_GT(open, 10000u);
    EXPECT_GT(closed, 10000u);
  }

  using FitsInTiles = RowsAsCells;

  TEST_F(
    FitsInTiles,
    ATileIsWhatEachCellSays
  )
  {
    std::size_t open = 0;
    std::size_t closed = 0;
    for (int round = 0; round < 240; ++round) {
      const int roughness = std::array{0, 3, 60, 900}[static_cast<std::size_t>(round) % 4u];
      NewGround(roughness);
      for (int shape = 0; shape < 6; ++shape) {
        moho::SFootprint footprint = NewFootprint(roughness);
        if (shape == 0) {
          footprint.mSizeX = footprint.mSizeZ = 1u;
        } else if (shape == 1) {
          footprint.mSizeX = static_cast<std::uint8_t>(Pick(1, 32));
          footprint.mSizeZ = static_cast<std::uint8_t>(Pick(1, 32));
        } else if (shape < 4) {
          footprint.mSizeX = static_cast<std::uint8_t>(Pick(1, 4)); // as most units have
          footprint.mSizeZ = static_cast<std::uint8_t>(Pick(1, 4));
        }
        if (Pick(0, 12) == 0) {
          footprint.mOccupancyCaps = moho::EOccupancyCaps::OC_AIR;
        }
        const int x = Pick(-40, kCells + 20);
        const int z = Pick(-40, kCells + 20);
        std::array<std::uint32_t, moho::CFootprintFits::kSide> tile;
        moho::OCCUPY_FitCells(footprint, *mGrid, x, z, tile);
        for (int row = 0; row < moho::CFootprintFits::kSide; ++row) {
          for (int column = 0; column < moho::CFootprintFits::kSide; ++column) {
            const bool fits = FitsOn(footprint, x + column, z + row);
            ASSERT_EQ((tile[static_cast<std::size_t>(row)] >> column) & 1u, fits ? 1u : 0u)
              << "round " << round << " shape " << shape << " at " << x + column << "," << z + row;
            (fits ? open : closed) += 1u;
          }
        }
      }
    }
    EXPECT_GT(open, 100000u);
    EXPECT_GT(closed, 100000u);
  }

  TEST_F(
    FitsInTiles,
    ATileFollowsItsGround
  )
  {
    std::size_t known = 0;
    for (int round = 0; round < 40; ++round) {
      const int roughness = std::array{3, 60}[static_cast<std::size_t>(round) % 2u];
      NewGround(roughness);
      mGrid->mFootprintFits.ForgetAll();
      const std::array<moho::SFootprint, 3> shapes{
        NewFootprint(roughness), NewFootprint(roughness), NewFootprint(roughness)
      };
      for (int step = 0; step < 60; ++step) {
        if (Pick(0, 3) == 0) {
          ChangeGround();
        }
        const moho::SFootprint& footprint = shapes[static_cast<std::size_t>(Pick(0, 3))];
        const int widest = Pick(0, 2) == 0 ? 9 : 65; // the small ones often lie in tiles that were read before
        const auto count = static_cast<std::uint32_t>(Pick(1, widest));
        const auto rows = static_cast<std::uint32_t>(Pick(1, widest));
        const int x = Pick(-64, kCells + 64 - static_cast<int>(count) + 1);
        const int z = Pick(-64, kCells + 64 - static_cast<int>(rows) + 1);
        std::array<std::uint64_t, 64> fits;
        moho::CFootprintFits& table = mGrid->mFootprintFits;
        if (table.Read(*mGrid, footprint, x, z, count, rows, fits.data(), true)) {
          ++known;
        } else {
          ASSERT_TRUE(table.Read(*mGrid, footprint, x, z, count, rows, fits.data(), false));
        }
        for (std::uint32_t row = 0u; row < rows; ++row) {
          std::uint64_t tested = 0u;
          for (std::uint32_t column = 0u; column < count; ++column) {
            tested |= FitsOn(footprint, x + static_cast<int>(column), z + static_cast<int>(row))
              ? std::uint64_t{1u} << column
              : std::uint64_t{0u};
          }
          ASSERT_EQ(fits[row], tested) << "round " << round << " step " << step << " from " << x << "," << z << " row "
                                       << row;
        }
      }
    }
    EXPECT_GT(known, 100u); // or the tiles are never kept
  }

  TEST_F(
    FitsInTiles,
    EveryKindOfChangeReachesEveryTile
  )
  {
    // The whole map is known before each change, so a tile that isn't told keeps its old answer.
    constexpr int kSpan = kCells + 64;
    std::array<int, 5> felt{}; // changes by kind after which the footprint fits elsewhere
    for (int round = 0; round < 300; ++round) {
      // An even, empty ground on which the footprint fits everywhere.
      NewGround(0);
      moho::CHeightField& field = *mMap.mHeightField;
      std::fill_n(field.data, field.width * field.height, std::uint16_t{2560});
      std::fill_n(mMap.mTerrainType.data, mMap.mTerrainType.width * mMap.mTerrainType.height, std::uint8_t{1});
      mMap.mBlocking[7] = 1u;
      for (scfa::BitArray2D* const structures : {&mGrid->terrainOccupation, &mGrid->waterOccupation}) {
        structures->FillRect(0, 0, kCells, kCells, false);
      }
      mGrid->mFootprintFits.ForgetAll();
      const bool onWater = Pick(0, 2) != 0;
      const auto caps = onWater ? moho::EOccupancyCaps::OC_WATER : moho::EOccupancyCaps::OC_LAND;
      mMap.mWaterEnabled = 1u;
      mMap.mWaterElevation = onWater ? 22.0f : 19.0f; // the ground is at 20
      moho::SFootprint footprint{};
      footprint.mSizeX = static_cast<std::uint8_t>(Pick(1, 32));
      footprint.mSizeZ = static_cast<std::uint8_t>(Pick(1, 32));
      footprint.mOccupancyCaps = caps;
      footprint.mMaxSlope = 0.5f;
      footprint.mMinWaterDepth = 1.0f;
      footprint.mMaxWaterDepth = 0.5f;
      const auto whole = [&](const bool fromTiles) {
        std::vector<std::uint64_t> fits;
        for (int z = -32; z < kSpan - 32; z += 32) {
          for (int x = -32; x < kSpan - 32; x += 32) {
            std::array<std::uint64_t, 32> rows{};
            if (fromTiles) {
              EXPECT_TRUE(mGrid->mFootprintFits.Read(*mGrid, footprint, x, z, 32u, 32u, rows.data(), false));
            } else {
              std::array<std::uint32_t, moho::CFootprintFits::kSide> tile;
              moho::OCCUPY_FitCells(footprint, *mGrid, x, z, tile);
              std::copy(tile.begin(), tile.end(), rows.begin());
            }
            fits.insert(fits.end(), rows.begin(), rows.end());
          }
        }
        return fits;
      };
      const int x = Pick(0, kCells - 4);
      const int z = Pick(0, kCells - 4);
      const scfa::Rect2i rect{x, z, x + Pick(1, 5), z + Pick(1, 5)};
      std::vector<std::uint64_t> before = whole(true);
      for (int kind = 0; kind < 5; ++kind) {
        switch (kind) {
        case 0:
          mGrid->ExecuteOccupy(caps, rect);
          break;
        case 1:
          mGrid->ReleaseOccupy(caps, rect);
          break;
        case 2: {
          const float elevation = 29.0f;
          mMap.mHeightField->SetElevationRect(rect, &elevation);
          break;
        }
        case 3:
          mMap.SetTerrainType(static_cast<std::uint32_t>((x + 30) % kCells), static_cast<std::uint32_t>(z), 7);
          break;
        default:
          mMap.mWaterElevation = onWater ? 19.0f : 22.0f;
          break;
        }
        std::vector<std::uint64_t> now = whole(true);
        ASSERT_EQ(now, whole(false)) << "round " << round << " kind " << kind << " at " << x << "," << z;
        felt[static_cast<std::size_t>(kind)] += now != before ? 1 : 0;
        before = std::move(now);
      }
    }
    for (const int times : felt) {
      EXPECT_GT(times, 250); // of 300
    }
  }

  TEST_F(
    FitsInTiles,
    FootprintsThatDifferInOneThingShareNoTile
  )
  {
    std::array<int, 7> apart{}; // by field: the two fit on other cells
    for (int round = 0; round < 1400; ++round) {
      NewGround(3);
      mGrid->mFootprintFits.ForgetAll();
      const moho::SFootprint one = NewFootprint(3);
      const moho::SFootprint two = NewFootprint(3);
      moho::SFootprint mixed = one;
      const auto field = static_cast<std::size_t>(round) % apart.size();
      switch (field) {
      case 0:
        mixed.mSizeX = two.mSizeX;
        break;
      case 1:
        mixed.mSizeZ = two.mSizeZ;
        break;
      case 2:
        mixed.mOccupancyCaps = two.mOccupancyCaps;
        break;
      case 3:
        mixed.mFlags = two.mFlags;
        break;
      case 4:
        mixed.mMaxSlope = two.mMaxSlope;
        break;
      case 5:
        mixed.mMinWaterDepth = two.mMinWaterDepth;
        break;
      default:
        mixed.mMaxWaterDepth = two.mMaxWaterDepth;
        break;
      }
      std::array<std::array<std::uint32_t, moho::CFootprintFits::kSide>, 2> tiles;
      for (const std::size_t at : {0u, 1u}) {
        const moho::SFootprint& footprint = at == 0u ? one : mixed;
        moho::OCCUPY_FitCells(footprint, *mGrid, 0, 0, tiles[at]);
        std::array<std::uint64_t, 32> rows{};
        ASSERT_TRUE(mGrid->mFootprintFits.Read(*mGrid, footprint, 0, 0, 32u, 32u, rows.data(), false));
        ASSERT_TRUE(std::equal(rows.begin(), rows.end(), tiles[at].begin())) << "round " << round;
      }
      apart[field] += tiles[0] != tiles[1] ? 1 : 0;
    }
    for (const int times : apart) {
      EXPECT_GT(times, 3); // of 200
    }
  }

  TEST_F(
    FitsInTiles,
    AsksForNothingItCannotAnswer
  )
  {
    std::array<std::uint64_t, 64> fits;
    moho::SFootprint footprint = NewFootprint(3);
    const auto reads = [&](const int x, const int z) {
      return mGrid->mFootprintFits.Read(*mGrid, footprint, x, z, 8u, 8u, fits.data(), false);
    };
    EXPECT_TRUE(reads(-64, -64));
    EXPECT_FALSE(reads(-65, 0));
    EXPECT_FALSE(reads(0, -65));
    EXPECT_FALSE(reads(kCells + 64, 0));
    EXPECT_FALSE(reads(0, kCells + 64));
    footprint.mSizeX = 32u;
    EXPECT_FALSE(reads(0, 0));
    footprint.mSizeX = 0u;
    EXPECT_FALSE(reads(0, 0));
  }

  TEST_F(
    FitsInTiles,
    TheSameFormationSlotAsWithoutThem
  )
  {
    std::size_t none = 0;
    std::size_t close = 0;
    std::size_t distant = 0;
    for (int round = 0; round < 160; ++round) {
      const int roughness = std::array{0, 3, 60, 900}[static_cast<std::size_t>(round) % 4u];
      NewGround(roughness);
      mGrid->mFootprintFits.ForgetAll();
      const std::array<moho::SFootprint, 2> shapes{NewFootprint(roughness), NewFootprint(roughness)};
      const std::uint32_t taken = std::array{0u, 2u, 10u, 200u}[static_cast<std::size_t>(Pick(0, 4))];
      for (int search = 0; search < 60; ++search) {
        if (Pick(0, 8) == 0) {
          ChangeGround();
        }
        const moho::SFootprint& footprint = shapes[static_cast<std::size_t>(Pick(0, 2))];
        moho::SCoordsVec2 from{
          static_cast<float>(Pick(-30 * 256, (kCells + 30) * 256)) / 256.0f,
          static_cast<float>(Pick(-30 * 256, (kCells + 30) * 256)) / 256.0f
        };
        if (Pick(0, 3) == 0) {
          from = {std::floor(from.x), std::floor(from.z)}; // sums that lie between two cells
        }
        switch (Pick(0, 60)) {
        case 0:
          from.x = std::numeric_limits<float>::quiet_NaN();
          break;
        case 1:
          from.z = 40000.0f;
          break;
        case 2:
          from.x = -300.0f;
          break;
        default:
          break;
        }
        std::vector<std::pair<std::uint32_t, std::uint32_t>> asked[2];
        moho::SCoordsVec2 slots[2]{{-1.0f, -1.0f}, {-1.0f, -1.0f}};
        bool found[2]{};
        for (const std::size_t way : {0u, 1u}) {
          const auto isFree = [&](const moho::SCoordsVec2& place) {
            asked[way].emplace_back(std::bit_cast<std::uint32_t>(place.x), std::bit_cast<std::uint32_t>(place.z));
            const std::uint32_t number =
              std::bit_cast<std::uint32_t>(place.x) * 7919u + std::bit_cast<std::uint32_t>(place.z) * 31u;
            return taken == 0u || (number >> 12) % taken == 1u;
          };
          found[way] = moho::FORMATION_FindSlotAround(
            *mGrid, way == 0u ? nullptr : &mGrid->mFootprintFits, footprint, from, isFree, slots[way]
          );
        }
        ASSERT_EQ(found[0], found[1]) << "round " << round << " search " << search << " " << from.x << "," << from.z;
        ASSERT_EQ(std::bit_cast<std::uint32_t>(slots[0].x), std::bit_cast<std::uint32_t>(slots[1].x));
        ASSERT_EQ(std::bit_cast<std::uint32_t>(slots[0].z), std::bit_cast<std::uint32_t>(slots[1].z));
        ASSERT_EQ(asked[0], asked[1]); // the unit's own tests see the same places in the same order
        const float distance = std::max(std::abs(slots[0].x - from.x), std::abs(slots[0].z - from.z));
        (!found[0] ? none : distance < 2.5f ? close : distant) += 1u;
      }
    }
    EXPECT_GT(none, 500u);
    EXPECT_GT(close, 300u);
    EXPECT_GT(distant, 200u);
  }

  TEST(
    FormationSlotRings,
    EndWithTheRingOfTheTwoThousandthTry
  )
  {
    std::int32_t tries = 0;
    moho::SCoordsVec2 slot{};
    const auto count = [&](std::int32_t, std::int32_t, const moho::SCoordsVec2&) {
      ++tries;
      return false;
    };
    EXPECT_FALSE(moho::FORMATION_WalkSlotRings({0.0f, 0.0f}, 1, moho::kLastSlotRing - 1, count, slot));
    EXPECT_LT(tries, 2000);
    EXPECT_FALSE(moho::FORMATION_WalkSlotRings({0.0f, 0.0f}, moho::kLastSlotRing, moho::kLastSlotRing, count, slot));
    EXPECT_EQ(tries, 2024);
  }
} // namespace
