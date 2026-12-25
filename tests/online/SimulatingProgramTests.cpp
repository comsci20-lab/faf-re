// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

// The simulating program a player's game runs beside itself in a game with carried players
// (src/online/SimulatingProgram.h): its arguments, the line that says it serves, and what it refuses to start with.

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "online/SimulatingProgram.h"

namespace
{
  using scfa::online::SimulatingProgramSpec;

  SimulatingProgramSpec Spec()
  {
    SimulatingProgramSpec spec;
    spec.program = "headless_live_x64.exe";
    spec.matchFile = "match.lua";
    spec.uid = 4242;
    spec.listen = "[::]:27350";
    spec.signalFolder = "out/signal";
    spec.folder = "out";
    spec.engineArgs = {"/init", "init_faf.lua"};
    return spec;
  }

  /** The value that follows `option` in `args`, or "<none>". */
  std::string After(
    const std::vector<std::string>& args,
    const std::string& option
  )
  {
    const auto at = std::ranges::find(args, option);
    return at != args.end() && at + 1 != args.end() ? *(at + 1) : std::string("<none>");
  }

  bool Has(
    const std::vector<std::string>& args,
    const std::string& option
  )
  {
    return std::ranges::find(args, option) != args.end();
  }
} // namespace

TEST(
  SimulatingProgram,
  ItsArgumentsNameTheMatchThePlayerAndWhereItServes
)
{
  const std::vector<std::string> args = scfa::online::SimulatingProgramArgs(Spec());
  EXPECT_EQ(After(args, "--live-match"), "match.lua");
  EXPECT_EQ(After(args, "--live-uid"), "4242");
  EXPECT_EQ(After(args, "--live-host-listen"), "[::]:27350");
  EXPECT_EQ(After(args, "--live-signal-dir"), "out/signal");
  EXPECT_EQ(After(args, "--pace"), "100");
  EXPECT_EQ(After(args, "--live-eject-seconds"), "10");
  EXPECT_EQ(After(args, "--live-wait-players"), "180");
  EXPECT_EQ(After(args, "/init"), "init_faf.lua");
  // Its own player's game joins it, and a program the others put out leaves its player in the game.
  EXPECT_TRUE(Has(args, "--live-own-seat"));
  EXPECT_TRUE(Has(args, "--live-keep-ejected"));
  // No schedule of its own: the player's game gives the orders.
  EXPECT_FALSE(Has(args, "--orders"));
  EXPECT_FALSE(Has(args, "--live-bind"));
  EXPECT_FALSE(Has(args, "--stop-beat"));
  EXPECT_NE(After(args, "--record").find("game.scfareplay"), std::string::npos);
  EXPECT_EQ(After(args, "/log"), scfa::online::SimulatingProgramLog(Spec()));
}

TEST(
  SimulatingProgram,
  TheRecordingGoesWhereTheGamesReplayWould
)
{
  scfa::online::SimulatingProgramSpec spec = Spec();
  spec.recording = "gpgnet://127.0.0.1:15000/4242/Player.SCFAreplay";
  const std::vector<std::string> args = scfa::online::SimulatingProgramArgs(spec);
  EXPECT_EQ(After(args, "--record"), spec.recording);
  // Its log and output stay in its own folder.
  EXPECT_EQ(After(args, "/log"), scfa::online::SimulatingProgramLog(Spec()));
}

TEST(
  SimulatingProgram,
  TheLinksStartFromTheGivenAddress
)
{
  SimulatingProgramSpec spec = Spec();
  spec.bindAddress = "192.0.2.7";
  EXPECT_EQ(After(scfa::online::SimulatingProgramArgs(spec), "--live-bind"), "192.0.2.7");
}

TEST(
  SimulatingProgram,
  ItsLinksGoThroughTheGameWhenTheGameCarriesThem
)
{
  SimulatingProgramSpec spec = Spec();
  const std::vector<std::string> own = scfa::online::SimulatingProgramArgs(spec);
  EXPECT_EQ(std::ranges::find(own, std::string("--live-tunnel")), own.end());
  spec.tunnel = "127.0.0.1:50123";
  EXPECT_EQ(After(scfa::online::SimulatingProgramArgs(spec), "--live-tunnel"), "127.0.0.1:50123");
}

TEST(
  SimulatingProgram,
  ItServesOnceItSaysSo
)
{
  EXPECT_FALSE(scfa::online::SimulatingProgramServes("LIVE: link to 1002 up after 4.54 s"));
  EXPECT_TRUE(
    scfa::online::SimulatingProgramServes(
      "LIVE: hosting 3 carried player(s) at 192.0.2.7:27321, 1 of them this player's from the start"
    )
  );
}

TEST(
  SimulatingProgram,
  ItDoesNotStartWithoutItsProgramOrItsMatch
)
{
  const std::filesystem::path folder = std::filesystem::temp_directory_path() / "scfa-simulating-program-test";
  std::error_code ignored;
  std::filesystem::create_directories(folder, ignored);
  SimulatingProgramSpec spec = Spec();
  spec.folder = (folder / "out").string();
  spec.signalFolder = (folder / "out" / "signal").string();
  spec.program = (folder / "no-such-program").string();
  const auto noProgram = scfa::online::SimulatingProgram::Start(spec);
  ASSERT_FALSE(noProgram.has_value());
  EXPECT_NE(noProgram.error().find("no simulating program"), std::string::npos) << noProgram.error();

  // A file that exists stands for the program; the match is the one missing now.
  const std::filesystem::path stand = folder / "stand-in";
  std::ofstream(stand) << "x";
  spec.program = stand.string();
  spec.matchFile = (folder / "no-such-match.lua").string();
  const auto noMatch = scfa::online::SimulatingProgram::Start(spec);
  ASSERT_FALSE(noMatch.has_value());
  EXPECT_NE(noMatch.error().find("no match file"), std::string::npos) << noMatch.error();
}
