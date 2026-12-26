// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Host test of the geometry debug view's panel text (src/moho/render/GeometryDebugText.cpp): the legend names every
// level with the colour the models get, and the rows under it say what the frame's counts and the switches mean.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "moho/render/GeometryDebug.h"

namespace
{
  using moho::geomdebug::BuildLines;
  using moho::geomdebug::FrameStats;
  using moho::geomdebug::Line;
  using moho::geomdebug::Settings;

  bool AnyLineHas(
    const std::vector<Line>& lines,
    const std::string& needle
  )
  {
    for (const Line& line : lines) {
      if (line.text.find(needle) != std::string::npos) {
        return true;
      }
    }
    return false;
  }
} // namespace

TEST(
  GeometryDebugText,
  LegendHasOneRowForEachLevelColour
)
{
  FrameStats stats;
  stats.levelRecords = {7000U, 500U, 300U, 150U, 50U};
  const std::vector<Line> lines = BuildLines(stats, Settings{});
  std::vector<std::uint32_t> swatches;
  for (const Line& line : lines) {
    if (line.swatch != 0) {
      swatches.push_back(line.swatch);
    }
  }
  // the models' five rows, then the ground's five in the same colours
  ASSERT_EQ(swatches.size(), 2U * moho::geomdebug::kLevelColors);
  for (std::size_t level = 0; level < moho::geomdebug::kLevelColors; ++level) {
    EXPECT_EQ(swatches[level], moho::geomdebug::LevelColor(level));
    EXPECT_EQ(swatches[moho::geomdebug::kLevelColors + level], moho::geomdebug::LevelColor(level));
    for (std::size_t other = 0; other < level; ++other) {
      EXPECT_NE(swatches[level], swatches[other]);
    }
  }
  EXPECT_TRUE(AnyLineHas(lines, "all of the model's own triangles: 7,000 models"));
  EXPECT_TRUE(AnyLineHas(lines, "level 4 and coarser: 50 models"));
  // a level past the last colour takes the last colour
  EXPECT_EQ(moho::geomdebug::LevelColor(9), moho::geomdebug::LevelColor(moho::geomdebug::kLevelColors - 1));
}

TEST(
  GeometryDebugText,
  SaysHowToTurnItOff
)
{
  const std::vector<Line> lines = BuildLines(FrameStats{}, Settings{});
  ASSERT_FALSE(lines.empty());
  EXPECT_NE(lines.front().text.find("Ctrl+Shift+F10"), std::string::npos);
  EXPECT_NE(lines.front().text.find("ren_GeometryDebug 0"), std::string::npos);
}

TEST(
  GeometryDebugText,
  AutoLodRowsFollowTheSwitch
)
{
  FrameStats stats;
  stats.trianglesDrawn = 1994454U;
  stats.trianglesFull = 4306346U;
  Settings settings;
  settings.autoLod = true;
  settings.autoLodPixels = 1.0f;
  std::vector<Line> lines = BuildLines(stats, settings);
  EXPECT_TRUE(AnyLineHas(lines, "1.99M triangles drawn of 4.31M, 54% saved"));
  EXPECT_TRUE(AnyLineHas(lines, "within 1 px (ren_MeshAutoLodPixels)"));

  settings.autoLod = false;
  stats.trianglesDrawn = stats.trianglesFull;
  lines = BuildLines(stats, settings);
  EXPECT_TRUE(AnyLineHas(lines, "ren_MeshAutoLod 0: every model draws all its triangles, 4.31M"));
  EXPECT_FALSE(AnyLineHas(lines, "saved"));

  settings.wreckLod = true;
  stats.trianglesDrawn = 1994454U;
  lines = BuildLines(stats, settings);
  EXPECT_TRUE(AnyLineHas(lines, "ren_WreckLod 1: a wreck far enough takes the coarsest level within 1 px"));
  EXPECT_TRUE(AnyLineHas(lines, "54% saved"));
  EXPECT_TRUE(AnyLineHas(lines, "ren_MeshAutoLod 0: every other model draws all its triangles;"));
}

TEST(
  GeometryDebugText,
  DrawsAndBones
)
{
  FrameStats stats;
  stats.meshDraws = 844U;
  stats.meshRecords = 62641U;
  stats.boneModels = 2150U;
  stats.boneReuses = 9040U;
  stats.bonesWritten = 41230U;
  Settings settings;
  std::vector<Line> lines = BuildLines(stats, settings);
  EXPECT_TRUE(AnyLineHas(lines, "DRAW CALLS    844 for 62,641 models, 74 to a draw"));
  EXPECT_TRUE(AnyLineHas(lines, "ren_MeshBoneTexture 0: every draw computes and sends"));

  settings.boneTextureWanted = true;
  lines = BuildLines(stats, settings);
  EXPECT_TRUE(AnyLineHas(lines, "could not take it"));

  settings.boneTextureInUse = true;
  lines = BuildLines(stats, settings);
  EXPECT_TRUE(AnyLineHas(
    lines, "41,230 bones of 2,150 models computed once and written into a texture the shaders read, reused 9,040 times"
  ));
}

TEST(
  GeometryDebugText,
  GroundRows
)
{
  FrameStats stats;
  stats.groundTriangles = 41203U;
  stats.groundVertices = 23117U;
  stats.groundDraws = 6U;
  Settings settings;
  settings.groundNearDetail = 2.0f;
  settings.groundFarDetail = 0.5f;
  std::vector<Line> lines = BuildLines(stats, settings);
  EXPECT_TRUE(AnyLineHas(lines, "GROUND    41,203 triangles from 23,117 vertices (room for 65,000), drawn 6 times"));
  EXPECT_TRUE(AnyLineHas(lines, "x2 near (ren_TerrainNearDetail), x0.5 far (ren_TerrainFarDetail)"));
  EXPECT_FALSE(AnyLineHas(lines, "made coarser"));
  EXPECT_TRUE(AnyLineHas(lines, "ren_ShowWireframe 1 draws the triangles' edges (off)"));

  stats.groundMadeCoarser = true;
  settings.wireframe = true;
  lines = BuildLines(stats, settings);
  EXPECT_TRUE(AnyLineHas(lines, "made coarser than asked, to fit its vertices"));
  EXPECT_TRUE(AnyLineHas(lines, "(on)"));
}

TEST(
  GeometryDebugText,
  GroundCellsAreCountedAndColouredByWidth
)
{
  EXPECT_EQ(moho::geomdebug::GroundCellLevel(0U), 0U);
  EXPECT_EQ(moho::geomdebug::GroundCellLevel(1U), 0U);
  EXPECT_EQ(moho::geomdebug::GroundCellLevel(2U), 1U);
  EXPECT_EQ(moho::geomdebug::GroundCellLevel(4U), 2U);
  EXPECT_EQ(moho::geomdebug::GroundCellLevel(8U), 3U);
  EXPECT_EQ(moho::geomdebug::GroundCellLevel(16U), 4U);
  EXPECT_EQ(moho::geomdebug::GroundCellLevel(256U), 4U);

  FrameStats stats;
  stats.groundCells = {5120U, 2040U, 310U, 44U, 7U};
  const std::vector<Line> lines = BuildLines(stats, Settings{});
  EXPECT_TRUE(AnyLineHas(lines, "the ground is tinted by the width of its mesh cells"));
  const char* const expected[moho::geomdebug::kLevelColors] = {
    "1 height sample wide, the finest: 5,120 cells",
    "2 wide: 2,040 cells",
    "4 wide: 310 cells",
    "8 wide: 44 cells",
    "16 and wider: 7 cells",
  };
  for (std::size_t level = 0; level < moho::geomdebug::kLevelColors; ++level) {
    bool found = false;
    for (const Line& line : lines) {
      found = found || (line.text == expected[level] && line.swatch == moho::geomdebug::LevelColor(level));
    }
    EXPECT_TRUE(found) << expected[level];
  }
}

TEST(
  GeometryDebugText,
  SaysTheStrategicIconsAreHidden
)
{
  EXPECT_TRUE(AnyLineHas(BuildLines(FrameStats{}, Settings{}), "strategic icons are hidden while it is on"));
}

TEST(
  GeometryDebugText,
  NothingDrawnDividesByNothing
)
{
  const std::vector<Line> lines = BuildLines(FrameStats{}, Settings{});
  EXPECT_TRUE(AnyLineHas(lines, "DRAW CALLS    0 for 0 models, 0 to a draw"));
}
