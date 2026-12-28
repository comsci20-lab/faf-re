// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: which maps and mods the launcher puts into the app's cache on Android
// (moho/app/FetchedFiles.h).

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "moho/app/FetchedFiles.h"
#include "platform/PlatformDefines.h"
#if SCFA_PLATFORM_POSIX
#include <sys/resource.h>

#include <csignal>
#endif

namespace
{
  class FetchedFiles : public ::testing::Test
  {
  protected:
    void SetUp() override
    {
      mRoot = std::filesystem::path(::testing::TempDir()) / "scfa_fetched_files";
      std::filesystem::remove_all(mRoot);
      mFolders = {mRoot / "vault", mRoot / "cache"};
      std::filesystem::create_directories(mFolders.own);
      std::filesystem::create_directories(mFolders.cache);
    }

    void TearDown() override
    {
      std::error_code error;
      std::filesystem::remove_all(mRoot, error);
    }

    [[nodiscard]] std::filesystem::path Place(
      const std::vector<std::string>& files,
      const bool forGame = true
    ) const
    {
      return moho::fetched::Place(mFolders, files, forGame);
    }

    /** A map's archive of one version, unpacked; its folder. */
    [[nodiscard]] std::filesystem::path Install(
      const std::string& terrain,
      const bool forGame
    ) const
    {
      const auto folder = moho::fetched::Install(
        {{"seton/", ""}, {"seton/seton_scenario.lua", "scenario"}, {"seton\\env\\seton.scmap", terrain}},
        "seton",
        mFolders,
        forGame
      );
      EXPECT_TRUE(folder) << folder.error();
      return folder.value_or(std::filesystem::path());
    }

    [[nodiscard]] static std::string Read(
      const std::filesystem::path& file
    )
    {
      std::ifstream in(file, std::ios::binary);
      return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    }

    static void Write(
      const std::filesystem::path& file,
      const std::string& text
    )
    {
      std::filesystem::create_directories(file.parent_path());
      std::ofstream(file, std::ios::binary) << text;
    }

    std::filesystem::path mRoot;
    moho::fetched::Folders mFolders;
  };

  TEST_F(
    FetchedFiles,
    OnlyWhatAGameNeedsGoesIntoTheCache
  )
  {
    const std::vector<std::string> files{"mod_info.lua", "hook/lua/sim/unit.lua", ""};
    EXPECT_EQ(Place(files), mFolders.cache);
    EXPECT_EQ(Place(files, false), mFolders.own) << "the player chose it";
  }

  // FAF's init file mounts these for the maps and mods in the player's folders, and knows no other folder.
  TEST_F(
    FetchedFiles,
    WhatLaysInAFolderOfTheGamesLanguageComesBack
  )
  {
    const std::filesystem::path product =
      std::filesystem::path("Gas Powered Games") / "Supreme Commander Forged Alliance";
    const std::filesystem::path vault = mRoot / "Documents" / "My Games" / product;
    const std::filesystem::path german = mRoot / "Documents" / "Eigene Spiele" / product;
    const std::filesystem::path french = mRoot / "Documents" / "Mes parties" / product;
    Write(vault / "mods" / "both" / "mod_info.lua", "the player's");
    Write(german / "mods" / "both" / "mod_info.lua", "an older one");
    Write(german / "mods" / "lost" / "mod_info.lua", "lost");
    Write(german / "replays" / "Ann" / "a.SCFAReplay", "a replay");
    Write(french / "maps" / "lost.v0001" / "lost_scenario.lua", "a map");
    Write(mRoot / "Documents" / "letters" / "mods" / "not one.txt", "the player's own");

    std::vector<std::filesystem::path> moved = moho::fetched::BringBack(vault);
    std::ranges::sort(moved);
    EXPECT_EQ(moved, (std::vector{vault / "maps" / "lost.v0001", vault / "mods" / "lost"}));
    EXPECT_EQ(Read(vault / "mods" / "lost" / "mod_info.lua"), "lost");
    EXPECT_EQ(Read(vault / "maps" / "lost.v0001" / "lost_scenario.lua"), "a map");
    // What the player has already stays, and so does everything that isn't a map or mod: the game looks for the replays
    // in the folder of its language.
    EXPECT_EQ(Read(vault / "mods" / "both" / "mod_info.lua"), "the player's");
    EXPECT_TRUE(std::filesystem::exists(german / "mods" / "both"));
    EXPECT_TRUE(std::filesystem::exists(german / "replays" / "Ann" / "a.SCFAReplay"));
    EXPECT_TRUE(std::filesystem::exists(mRoot / "Documents" / "letters" / "mods" / "not one.txt"));

    EXPECT_TRUE(moho::fetched::BringBack(vault).empty()); // nothing more at the next start
    EXPECT_TRUE(moho::fetched::BringBack(mRoot / "none" / "My Games" / product).empty());
  }

  TEST_F(
    FetchedFiles,
    WhatTheInitFileMountsOnTheSideStaysWithThePlayer
  )
  {
    EXPECT_EQ(Place({"mod_info.lua", "Sounds/Units.xwb"}), mFolders.own);
    EXPECT_EQ(Place({"Mission_scenario.lua", "movies/intro.sfd"}), mFolders.own);
    EXPECT_EQ(Place({"mod_info.lua", "custom-strategic-icons\\a.dds"}), mFolders.own);
    EXPECT_EQ(Place({"mod_info.lua", "custom-strategic-icons.scd"}), mFolders.own);
    EXPECT_EQ(Place({"mod_info.lua", "lua/sounds/list.lua", "sounds.lua"}), mFolders.cache);
  }

  TEST_F(
    FetchedFiles,
    AMapIsFoundInEitherFolderAndThePlayersFirst
  )
  {
    std::filesystem::create_directories(mFolders.cache / "seton");
    EXPECT_EQ(moho::fetched::Find(mFolders, "seton"), mFolders.cache / "seton");
    std::filesystem::create_directories(mFolders.own / "seton");
    EXPECT_EQ(moho::fetched::Find(mFolders, "seton"), mFolders.own / "seton");
    EXPECT_EQ(moho::fetched::Find(mFolders, "nowhere"), mFolders.own / "nowhere");
  }

  TEST_F(
    FetchedFiles,
    WhatTheGameFetchedReplacesOnlyItsOwnOlderCopy
  )
  {
    const std::filesystem::path theirs = Install("the player's", false);
    EXPECT_EQ(theirs, mFolders.own / "seton");
    EXPECT_FALSE(moho::fetched::Cached(mFolders, theirs));
    (void)Install("older", true);
    const std::filesystem::path cached = Install("newer", true);
    EXPECT_EQ(cached, mFolders.cache / "seton");
    EXPECT_TRUE(moho::fetched::Cached(mFolders, cached));
    EXPECT_EQ(Read(cached / "env" / "seton.scmap"), "newer");
    EXPECT_EQ(Read(theirs / "env" / "seton.scmap"), "the player's");
    EXPECT_FALSE(std::filesystem::exists(mFolders.cache / "seton.part"));
  }

  // The player chose it now: a copy in the cache would only take room, and come back once theirs is removed.
  TEST_F(
    FetchedFiles,
    WhatThePlayerGetsTakesTheCachedCopyAway
  )
  {
    ASSERT_TRUE(std::filesystem::is_directory(Install("fetched", true)));
    const std::filesystem::path theirs = Install("chosen", false);
    EXPECT_EQ(Read(theirs / "env" / "seton.scmap"), "chosen");
    EXPECT_FALSE(std::filesystem::exists(mFolders.cache / "seton"));
  }

  TEST_F(
    FetchedFiles,
    ACachedFolderIsWholeUntilAFileOfItGoes
  )
  {
    const std::filesystem::path cached = Install("terrain", true);
    EXPECT_TRUE(moho::fetched::Whole(cached));
    std::filesystem::remove(cached / "env" / "seton.scmap");
    EXPECT_FALSE(moho::fetched::Whole(cached)) << "its scenario is still there";
    (void)Install("terrain", true);
    std::filesystem::remove(cached / ".whole");
    EXPECT_FALSE(moho::fetched::Whole(cached));
    EXPECT_FALSE(moho::fetched::Whole(mFolders.cache / "nowhere"));
  }

  // Windows, Linux and macOS have one folder for both.
  TEST_F(
    FetchedFiles,
    WithoutACacheAllIsThePlayers
  )
  {
    mFolders.cache = mFolders.own;
    EXPECT_EQ(Place({"mod_info.lua"}), mFolders.own);
    EXPECT_EQ(moho::fetched::Find(mFolders, "Balance"), mFolders.own / "Balance");
    const std::filesystem::path folder = Install("terrain", true);
    EXPECT_FALSE(moho::fetched::Cached(mFolders, folder));
    EXPECT_TRUE(std::filesystem::exists(folder / "seton_scenario.lua"));
    EXPECT_FALSE(std::filesystem::exists(folder / ".whole")) << "FAF's client reads this folder too";
  }
} // namespace

#if SCFA_PLATFORM_POSIX
TEST_F(
  FetchedFiles,
  AWriteThatFailsOnlyWhenTheFileIsClosedIsAnError
)
{
  // A limit on a file's size stands in for a full disk. The bytes fit the stream's buffer, so that nothing goes to the
  // disk before the file is closed.
  rlimit before{};
  ASSERT_EQ(::getrlimit(RLIMIT_FSIZE, &before), 0);
  const auto handler = std::signal(SIGXFSZ, SIG_IGN);
  rlimit small = before;
  small.rlim_cur = 100;
  ASSERT_EQ(::setrlimit(RLIMIT_FSIZE, &small), 0);
  const auto written = moho::fetched::WriteWhole(mFolders.own / "replay", std::string(500, 'r'));
  ASSERT_EQ(::setrlimit(RLIMIT_FSIZE, &before), 0);
  (void)std::signal(SIGXFSZ, handler);
  EXPECT_FALSE(written);
  EXPECT_TRUE(std::filesystem::is_empty(mFolders.own)); // neither the file nor a part of it
}
#endif
