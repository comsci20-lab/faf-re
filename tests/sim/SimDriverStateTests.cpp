// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The sim driver's state is asked for without its lock (the server's and the replay runner's loops, the crash report)
// while the driver's own threads change it.

#include <chrono>
#include <memory>
#include <stdexcept>
#include <thread>

#include <gtest/gtest.h>

#include "NoRules.h"
#include "moho/misc/LaunchInfoBase.h"
#include "moho/net/CClientManagerImpl.h"
#include "moho/sim/SimDriver.h"

namespace
{
  /** Rules that stop the sim's construction at its first use of them, so the driver ends in Failed. */
  class StoppingRules final : public scfa::tests::NoRules
  {
  public:
    void ExportToLuaState(
      LuaPlus::LuaState*
    ) override
    {
      throw std::runtime_error("no blueprints in this test");
    }
  };

  class TestLaunch final : public moho::LaunchInfoBase
  {
  public:
    void Create(
      std::shared_ptr<void>&
    ) override
    {}
  };

  // Shows a fault only under the thread checker.
  TEST(
    SimDriverState,
    TheStateCanBeAskedForWhileTheSimIsMade
  )
  {
    StoppingRules rules;
    const auto launch = std::make_shared<TestLaunch>();
    launch->mGameRules = &rules;
    // On the heap, as in the game.
    const std::unique_ptr<moho::CSimDriver> driver(new moho::CSimDriver(
      fa::auto_ptr<scfa::Stream>(),
      fa::auto_ptr<moho::CClientManagerImpl>(moho::CLIENT_CreateClientManager(1u, nullptr, 0, true)),
      launch,
      0u
    ));

    const auto giveUp = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (driver->DiagDriverState() != moho::EDriverState::Failed && std::chrono::steady_clock::now() < giveUp) {
      EXPECT_EQ(driver->DiagDispatchBeat(), 1);
      EXPECT_EQ(driver->DiagNextIssueBeat(), 1);
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    EXPECT_EQ(driver->DiagDriverState(), moho::EDriverState::Failed);
  }
} // namespace
