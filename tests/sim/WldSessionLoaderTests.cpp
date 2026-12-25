// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The session loader's scenarios (src/moho/sim/CWldSessionLoaderImpl.cpp): one whose load stopped at an error, with no
// map, isn't handed out again; the next request for that map loads it afresh, as its file may be there by then.

#include <gtest/gtest.h>

#include "moho/sim/CWldSessionLoaderImpl.h"
#include "moho/sim/WldSessionInfo.h"

namespace
{
  constexpr const char* kMap = "/maps/scmp_019/scmp_019.scmap";

  TEST(
    WldSessionLoader,
    AScenarioWhoseLoadFailedIsLoadedAgain
  )
  {
    moho::CWldSessionLoaderImpl loader;
    fa::string mods;
    moho::SWldScenarioInfo* const failed = loader.GetScenarioInfo(kMap, &mods, true);
    failed->mLoaded = true; // what Update sets when the load stops at an error: loaded, with no map

    moho::SWldScenarioInfo* const again = loader.GetScenarioInfo(kMap, &mods, true);
    EXPECT_NE(again, failed);
    EXPECT_TRUE(failed->mUnloadRequested);
    EXPECT_FALSE(again->mLoaded);
    EXPECT_EQ(loader.mGameData, again);
  }

  TEST(
    WldSessionLoader,
    ALaunchAfterAFailedPrefetchLoadsTheMapAgain
  )
  {
    moho::CWldSessionLoaderImpl loader;
    fa::string mods;
    moho::SWldScenarioInfo* const failed = loader.GetScenarioInfo(kMap, &mods, true);
    failed->mLoaded = true;

    moho::SWldScenarioInfo* const launch = loader.CreateScenarioInfo(kMap, &mods);
    EXPECT_NE(launch, failed);
    EXPECT_TRUE(failed->mUnloadRequested);
    EXPECT_FALSE(launch->mLoaded);
  }

  TEST(
    WldSessionLoader,
    TakingTheGameDataLetsGoOfItAsTheActiveLoad
  )
  {
    moho::CWldSessionLoaderImpl loader;
    fa::string mods;
    moho::SWldScenarioInfo* const scenario = loader.GetScenarioInfo(kMap, &mods, true);
    scenario->mLoaded = true;
    loader.mActiveLoadScenario = scenario; // the load ended after Update's check of the active load

    moho::SWldGameData gameData{};
    (void)loader.LoadGameData(&gameData);
    EXPECT_EQ(loader.mActiveLoadScenario, nullptr);
    EXPECT_EQ(loader.mGameData, nullptr);
  }

  TEST(
    WldSessionLoader,
    AScenarioStillLoadingIsHandedOutAgain
  )
  {
    moho::CWldSessionLoaderImpl loader;
    fa::string mods;
    moho::SWldScenarioInfo* const first = loader.GetScenarioInfo(kMap, &mods, true);
    EXPECT_EQ(loader.GetScenarioInfo(kMap, &mods, true), first);
    EXPECT_FALSE(first->mUnloadRequested);
  }
} // namespace
