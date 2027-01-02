// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The performance panel's drag and ren_PerformancePanelReset (src/moho/render/PerformancePanelPlace.h, issue #1496),
// with the console itself and a store that writes down what it is asked.

#include "moho/render/PerformancePanelPlace.h"

#include <chrono>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>

#include <gtest/gtest.h>

#include "moho/console/CConCommand.h"
#include "moho/misc/StartupHelpers.h"
#include "moho/render/PerformanceHooks.h"

namespace
{
  using namespace moho::perfpanel;

  constexpr Size kPanel{260.0f, 80.0f};
  constexpr Size kScreen{1920.0f, 1080.0f};
  constexpr const char* kCommand = "ren_PerformancePanelReset";

  class Notes final : public PlaceStore
  {
  public:
    [[nodiscard]] std::optional<Place> Read() override
    {
      calls += "read ";
      if (during) {
        during();
      }
      return kept;
    }

    void Keep(
      const std::optional<Place> place
    ) override
    {
      calls += place ? "keep " : "forget ";
      kept = place;
    }

    std::string calls;
    std::optional<Place> kept;
    std::function<void()> during;
  };

  /**
   * What the command does on a thread of its own, as a script of the simulation calls it. False: it still waits.
   */
  [[nodiscard]] bool CommandReturns()
  {
    // Detached by the promise: a command that waits for this thread must fail the test, not hang it.
    auto done = std::make_shared<std::promise<void>>();
    std::future<void> returned = done->get_future();
    std::thread([done = std::move(done)] {
      moho::CON_Execute(kCommand);
      done->set_value();
    }).detach();
    return returned.wait_for(std::chrono::seconds(20)) == std::future_status::ready;
  }

  /**
   * The mouse takes the panel at its corner and lets it go `to` pixels further left and lower.
   */
  void DragBy(
    PanelPlace& place,
    PlaceStore& store,
    const float to
  )
  {
    place.Take(1000.0f, 20.0f, {1010.0f, 10.0f});
    place.Move(1000.0f - to, 20.0f + to, kPanel, kScreen);
    place.LetGo(store);
  }

  TEST(
    PerformancePanelPlace,
    TheCommandWaitsForNoLockAndWritesNothing
  )
  {
    gPlaceResetAsked = false;
    Notes store;
    store.kept = Place{0.5f, 0.25f};
    PanelPlace place;
    bool returned = false;
    store.during = [&returned] { // the panel's lock is held here
      returned = CommandReturns();
    };
    {
      const std::lock_guard<std::recursive_mutex> preferences(moho::USER_PreferencesLock());
      ASSERT_TRUE(place.Get(store).has_value());
    }
    EXPECT_TRUE(returned) << kCommand << " waited for the panel or for the preferences";
    EXPECT_TRUE(gPlaceResetAsked);
    EXPECT_EQ(store.calls, "read ");
    EXPECT_TRUE(place.Get(store).has_value()) << "the panel stays until its own thread puts it back";
  }

  TEST(
    PerformancePanelPlace,
    ItsOwnThreadPutsItBackOnce
  )
  {
    gPlaceResetAsked = false;
    Notes store;
    store.kept = Place{0.5f, 0.25f};
    PanelPlace place;
    place.ResetIfAsked(store);
    EXPECT_EQ(store.calls, "") << "nobody asked";

    // Asked for twice, before the panel was ever drawn: one reset, and the old place is not read after it.
    moho::CON_Execute(kCommand);
    moho::CON_Execute(kCommand);
    place.ResetIfAsked(store);
    place.ResetIfAsked(store);
    EXPECT_EQ(store.calls, "forget ");
    EXPECT_FALSE(place.Get(store).has_value());
    EXPECT_EQ(store.calls, "forget ");
  }

  TEST(
    PerformancePanelPlace,
    ADragAfterTheResetCounts
  )
  {
    gPlaceResetAsked = false;
    Notes store;
    PanelPlace place;
    DragBy(place, store, 100.0f);
    ASSERT_TRUE(store.kept.has_value());
    const float first = store.kept->right;

    moho::CON_Execute(kCommand);
    place.ResetIfAsked(store);
    DragBy(place, store, 200.0f);
    EXPECT_EQ(store.calls, "keep forget keep ");
    ASSERT_TRUE(store.kept.has_value());
    EXPECT_LT(store.kept->right, first);
  }

  TEST(
    PerformancePanelPlace,
    AResetEndsTheDrag
  )
  {
    gPlaceResetAsked = false;
    Notes store;
    PanelPlace place;
    place.Take(1000.0f, 20.0f, {1010.0f, 10.0f});
    place.Move(900.0f, 120.0f, kPanel, kScreen);
    place.Reset(store); // the double click on the handle
    place.Move(800.0f, 220.0f, kPanel, kScreen);
    place.LetGo(store);
    EXPECT_EQ(store.calls, "forget ");
    EXPECT_FALSE(place.Get(store).has_value());
  }

  TEST(
    PerformancePanelPlace,
    AClickOnTheHandleKeepsNothing
  )
  {
    Notes store;
    PanelPlace place;
    DragBy(place, store, 0.0f);
    EXPECT_EQ(store.calls, "");
  }
} // namespace
