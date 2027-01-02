// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

// Counters stand in for measurement and drawing. The engine's files are read for a way round the hooks.

#include "moho/render/PerformanceHooks.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include <gtest/gtest.h>

namespace
{
  int gCalls = 0;
  int gDraws = 0;
  bool gRequested = false;
} // namespace

namespace moho::perfpanel
{
  bool ren_PerformancePanel = false;

  void measured::Sample()
  {
    ++gCalls;
    if (ren_PerformancePanel || gRequested) {
      scfa::gal::gFrameCounters.on = true;
    } else {
      scfa::gal::gFrameCounters = {};
    }
  }

  void measured::ResetPlace()
  {
    gPlaceResetAsked = false;
    ++gCalls;
  }

  void measured::HeldByLimit() noexcept
  {
    ++gCalls;
  }

  void measured::FrameStart() noexcept
  {
    ++gCalls;
  }

  bool opened::Mouse(
    unsigned,
    float,
    float
  )
  {
    ++gCalls;
    return true;
  }

  void opened::Draw(
    CD3DPrimBatcher*,
    float,
    float
  )
  {
    ++gCalls;
    ++gDraws;
  }
} // namespace moho::perfpanel

namespace
{
  using namespace moho::perfpanel;

  /**
   * One frame as the engine makes it, with the mouse moved. True: the panel took the mouse.
   */
  bool Frame()
  {
    NoteHeldByLimit();
    NoteFrameStart();
    {
      const scfa::gal::DisplayWaitScope wait;
    }
    Sync();
    const bool taken = OnMouse(0x0200, 1.0f, 1.0f);
    Draw(nullptr, 1920.0f, 1080.0f);
    return taken;
  }

  TEST(
    PerformanceHooks,
    AClosedPanelIsNeverCalled
  )
  {
    ren_PerformancePanel = false;
    gCalls = 0;
    for (int frame = 0; frame < 1000; ++frame) {
      EXPECT_FALSE(Frame());
    }
    EXPECT_EQ(gCalls, 0);
    EXPECT_EQ(scfa::gal::gFrameCounters.displayWaitMs, 0.0f) << "the renderer counts nothing either";

    // The counters do count, so the zero above means something.
    ren_PerformancePanel = true;
    EXPECT_TRUE(Frame());
    EXPECT_EQ(gCalls, 3) << "sampling enables counting at the first render, then mouse and drawing";
    EXPECT_TRUE(Frame());
    EXPECT_EQ(gCalls, 8) << "the timing hooks count as well from the next frame";

    ren_PerformancePanel = false;
    EXPECT_FALSE(Frame());
    EXPECT_EQ(gCalls, 11) << "closing is seen by the sampler once";
    EXPECT_FALSE(Frame());
    EXPECT_EQ(gCalls, 11);
  }

  TEST(
    PerformanceHooks,
    ARequestedReadingCountsWithThePanelClosed
  )
  {
    ren_PerformancePanel = false;
    scfa::gal::gFrameCounters = {};
    gCalls = 0;
    gDraws = 0;

    gRequested = true;
    scfa::gal::gFrameCounters.on = true;
    EXPECT_FALSE(Frame());
    EXPECT_TRUE(scfa::gal::gFrameCounters.on);
    EXPECT_EQ(gCalls, 3) << "sample the frame and count frame-limit wait, without drawing or mouse handling";
    EXPECT_EQ(gDraws, 0);

    gRequested = false;
    EXPECT_FALSE(Frame());
    EXPECT_FALSE(scfa::gal::gFrameCounters.on);
    EXPECT_EQ(gCalls, 6) << "the sampler ends collection";
    gCalls = 0;
    EXPECT_FALSE(Frame());
    EXPECT_EQ(gCalls, 0);
    EXPECT_EQ(scfa::gal::gFrameCounters.displayWaitMs, 0.0f);
  }

  /**
   * The command of the console, asked for on another thread: the next frame does it once, with the panel closed too.
   */
  TEST(
    PerformanceHooks,
    AnAskedResetIsDoneByTheNextFrame
  )
  {
    ren_PerformancePanel = false;
    scfa::gal::gFrameCounters = {};
    gCalls = 0;
    gPlaceResetAsked = true;
    EXPECT_FALSE(Frame());
    EXPECT_EQ(gCalls, 1);
    EXPECT_FALSE(scfa::gal::gFrameCounters.on) << "nothing is measured for it";
    EXPECT_FALSE(Frame());
    EXPECT_EQ(gCalls, 1);
  }

  /**
   * How many saves of the preferences in `text` come without a pending reset of the panel's place right before them.
   */
  [[nodiscard]] int SavesWithoutTheReset(
    const std::string& text
  )
  {
    const std::string save = "USER_SavePreferences();";
    int without = 0;
    for (std::size_t at = text.find(save); at != std::string::npos; at = text.find(save, at + 1)) {
      const std::string above = text.substr(0, text.rfind('\n', at)); // a save on the first line has itself above
      const std::size_t line = above.rfind('\n');                     // npos + 1 is 0: the first line
      without += above.substr(line + 1).contains("perfpanel::ApplyPlaceReset();") ? 0 : 1;
    }
    return without;
  }

  /**
   * Issue #1496: a reset that was asked for after the last frame is in the file all the same. These two files end the
   * game, and no test can run that.
   */
  TEST(
    PerformanceHooks,
    EverySaveAtTheEndHasTheAskedReset
  )
  {
    EXPECT_EQ(SavesWithoutTheReset("  a();\n  moho::USER_SavePreferences();\n"), 1);
    EXPECT_EQ(SavesWithoutTheReset("  moho::perfpanel::ApplyPlaceReset();\n  moho::USER_SavePreferences();\n"), 0);
    for (const char* const name : {"CScApp.cpp", "OnlineLauncher.cpp"}) {
      std::ifstream file(std::string(SCFA_SOURCE_DIR "/src/moho/app/") + name, std::ios::binary);
      const std::string text{std::istreambuf_iterator<char>(file), {}};
      EXPECT_TRUE(text.contains("USER_SavePreferences();")) << name << " no longer saves, so this looks at nothing";
      EXPECT_EQ(SavesWithoutTheReset(text), 0) << name;
    }
  }

  /**
   * The words by which a file of the engine goes round the hooks; empty: it does not.
   */
  [[nodiscard]] std::string WayRound(
    const std::string& text
  )
  {
    for (const char* const words :
         {"render/PerformancePanel.h",
          "render/PerformancePanelPlace.h",
          "render/PerformanceReading.h",
          "render/PerformanceNetwork.h",
          "render/PerformancePlace.h",
          "opened::",
          "measured::"}) {
      if (text.contains(words)) {
        return words;
      }
    }
    return {};
  }

  TEST(
    PerformanceHooks,
    TheEngineKnowsOnlyTheHooks
  )
  {
    EXPECT_NE(WayRound("#include \"moho/render/PerformancePanel.h\"\n"), "");
    EXPECT_NE(WayRound("moho::perfpanel::opened::Draw(batcher, 1, 1);"), "");
    EXPECT_NE(WayRound("moho::perfpanel::measured::Sample();"), "");
    EXPECT_EQ(WayRound("#include \"moho/render/PerformanceHooks.h\"\n"), "");

    int users = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(SCFA_SOURCE_DIR "/src")) {
      const std::filesystem::path& path = entry.path();
      const std::string ending = path.extension().string();
      if (
        (ending != ".cpp" && ending != ".h" && ending != ".hpp" && ending != ".mm") ||
        path.filename().string().starts_with("Performance")
      ) {
        continue;
      }
      std::ifstream file(path, std::ios::binary);
      const std::string text{std::istreambuf_iterator<char>(file), {}};
      EXPECT_EQ(WayRound(text), "") << path
                                    << " goes round src/moho/render/PerformanceHooks.h, which keeps a closed panel "
                                    << "from costing anything";
      users += text.contains("PerformanceHooks.h") ? 1 : 0;
    }
    EXPECT_GE(users, 3) << "the hooks are no longer found, so this test looks at nothing";
  }
} // namespace
