// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. Source-available; see LICENSE.
// The buttons of the touch scheme Griff in FAF's UI (data/scfa/modules/lua/ui/griff/griffhud.lua): Time and a replay's
// timeline bar, the key actions' rows, the draft's tick with Plus's + and a pressed button's glow. FAF's controls,
// layout and skin are stand-ins that take whatever is asked of them.

#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaGriffHud : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run(R"(
        local StandIn = {}
        local function New() return setmetatable({}, StandIn) end
        buttons = {}
        StandIn.__index = New
        StandIn.__call = New
        StandIn.__newindex = function(control, key, value)
          rawset(control, key, value)
          if key == 'name' then buttons[value] = control end
        end

        -- FAF's bar (replay_timeline.lua), which comes up while the mouse is at the screen's bottom or it is pinned.
        bar = {pinned = false}
        function bar.Toggle() bar.pinned = not bar.pinned end
        function MouseSeenByTheBar() return (rawget(bar, 'GetMouseScreenPos') or GetMouseScreenPos)()[2] end

        local files = {['/lua/ui/game/replay_timeline.lua'] = bar}
        function DiskGetFileInfo(name) return files[name] end
        function import(name) return files[name] or New() end
        function SessionIsReplay() return true end
        function GetMouseScreenPos() return {800, 1070} end
        function Griff_Wanted() return griff end
        function Sound() end
        function PlaySound() end)");
      LoadHud();
      Run("griff = true Create(import('the parent'))");
    }

    /** Loads griffhud.lua, which imports what `import` gives at that time. */
    void LoadHud()
    {
      const std::string path = std::string(SCFA_GRIFF_LUA_DIR) + "/griffhud.lua";
      std::ifstream in(path, std::ios::binary);
      ASSERT_TRUE(in.good()) << path;
      Run(std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()));
    }

    /** Stand-ins for what Frame asks of the touch layer and the layout; the rail's looks are `looks`. */
    void StandInsForFrame()
    {
      Run(R"(
        -- The layout's sizes are stand-ins too, and so is the map's corner the tick stands at without the panels'
        -- anchors: what is reckoned with them is a stand-in.
        getmetatable(import('a size')).__sub = function(size) return size end
        looks = 0
        function Griff_Hud() return looks, 0, 0 end
        function Griff_DraftPlans() return 0 end
        function Griff_Escapes() return false end
        function Griff_Marked() end
        function Griff_HudPlaces(...) said = arg end
        anchors = {top = -1, left = -1})");
    }
  };

  // Each texture of the engine's own that the HUD names (/scfa/...) is in data/scfa, which the game mounts at /scfa:
  // without it a button is a plain square.
  TEST_F(
    LuaGriffHud,
    TheEnginesOwnTexturesAreInItsData
  )
  {
    Run(R"(
      named = {}
      local others = import
      local bitmaps = {
        Bitmap = function(parent, texture)
          if type(texture) == 'string' and string.find(texture, '^/scfa/') then
            named[texture] = true
          end
          return others('a bitmap')
        end,
      }
      function import(name)
        if name == '/lua/maui/bitmap.lua' then return bitmaps end
        return others(name)
      end)");
    LoadHud();
    Run("Create(import('the parent'))");
    std::istringstream names(
      Str("local list = {} for name in named do table.insert(list, name) end return table.concat(list, ';')")
    );
    const std::filesystem::path data = std::filesystem::path(SCFA_GRIFF_LUA_DIR) / ".." / ".." / ".." / "..";
    int found = 0;
    for (std::string name; std::getline(names, name, ';'); ++found) {
      EXPECT_TRUE(std::filesystem::is_regular_file(data / name.substr(std::string("/scfa/").size()))) << name;
    }
    EXPECT_GT(found, 0) << "the buttons' key frame";
  }

  // The mouse is where the last finger was, so a map moved down to the screen's bottom opened the bar.
  TEST_F(
    LuaGriffHud,
    AFingerAtTheBottomLeavesTheTimelineBarAlone
  )
  {
    EXPECT_EQ(Num("return MouseSeenByTheBar()"), 0);
    // The scheme that plays the fingers as the mouse has no Time: there the bottom opens the bar.
    Run("griff = false");
    EXPECT_EQ(Num("return MouseSeenByTheBar()"), 1070);
  }

  TEST_F(
    LuaGriffHud,
    TimeOpensTheTimelineBarAndPutsItAway
  )
  {
    Run("buttons.timeline:HandleEvent({Type = 'ButtonPress'})");
    EXPECT_TRUE(Bool("return bar.pinned"));
    Run("buttons.timeline:HandleEvent({Type = 'ButtonRelease'})");
    EXPECT_TRUE(Bool("return bar.pinned"));
    Run("buttons.timeline:HandleEvent({Type = 'ButtonPress'})");
    EXPECT_FALSE(Bool("return bar.pinned"));
  }

  // Putting an action in or out makes the key actions' rows anew; a failure there costs them alone, as when the rail
  // is made, instead of leaving destroyed rows for each frame to show, which stops the rail.
  TEST_F(
    LuaGriffHud,
    KeyActionsThatFailWhenMadeAnewCostThemAlone
  )
  {
    Run(R"(
      local others = import
      keys = {
        Pinned = function()
          if failing then error('no actions') end
          return {}
        end,
        Open = function(changed) changed() end,
      }
      function import(name)
        if name == '/scfa/modules/lua/ui/griff/griffkeys.lua' then return keys end
        return others(name)
      end
      function WARN(text) warned = text end)");
    LoadHud();
    Run("Create(import('the parent'))");
    Run("failing = true buttons.keys:HandleEvent({Type = 'ButtonPress'})");
    EXPECT_TRUE(Bool("return warned ~= nil and string.find(warned, 'no actions') ~= nil"));
  }

  // The touch layer does not know the builders' orders: where the tick with Plus's + does not show, the HUD says it
  // aside, which leaves a finger on its place to the map.
  TEST_F(
    LuaGriffHud,
    TheTickWithPlusTakesAFingerOnlyWhereItShows
  )
  {
    StandInsForFrame();
    Run(R"(
      local tickPlus = buttons.tickplus
      function tickPlus:Show() self.shown = true end
      function tickPlus:Hide() self.shown = false end)");
    Run("Frame({}, 0.1, anchors, false, false, false)");
    EXPECT_EQ(Num("return said.n"), 30);
    EXPECT_EQ(Num("return said[30]"), 1) << "the plans it queued would never be built";
    EXPECT_EQ(Num("return said[20]"), 0) << "the tick takes the finger";
    EXPECT_FALSE(Bool("return buttons.tickplus.shown"));
    Run("Frame({}, 0.1, anchors, false, false, true)");
    EXPECT_EQ(Num("return said[30]"), 0);
    EXPECT_TRUE(Bool("return buttons.tickplus.shown"));
  }

  // A key action runs at the press, which the touch layer doesn't hold: the press lights FAF's glow over its button at
  // its brightest, and it fades within a third of a second, so that the player sees the tap was taken.
  TEST_F(
    LuaGriffHud,
    AKeyActionLightsUpAtATapAndFades
  )
  {
    Run(R"(
      local others = import
      keys = {
        Pinned = function() return {{'spreadattack', 'Spread', 'attack'}} end,
        Run = function(name) ran = name end,
      }
      function import(name)
        if name == '/scfa/modules/lua/ui/griff/griffkeys.lua' then return keys end
        return others(name)
      end)");
    LoadHud();
    Run("Create(import('the parent'))");
    StandInsForFrame();
    Run(R"(
      glow = buttons.spreadattack.glow
      function glow:SetAlpha(alpha) self.alpha = alpha end
      buttons.spreadattack:HandleEvent({Type = 'ButtonPress'}))");
    EXPECT_EQ(Str("return ran"), "spreadattack");
    EXPECT_NEAR(Num("return glow.alpha"), 0.4, 1e-6) << "the tap shows at once";
    Run("Frame({}, 0.1, anchors, false, false, false)");
    EXPECT_NEAR(Num("return glow.alpha"), 0.28, 1e-6) << "it fades";
    Run("for i = 1, 3 do Frame({}, 0.1, anchors, false, false, false) end");
    EXPECT_EQ(Num("return glow.alpha"), 0.0);
  }

  // A finger on Box lights its glow at its brightest at once, which a quick tap wouldn't reach rising from nothing, and
  // after the lift it fades from where it was.
  TEST_F(
    LuaGriffHud,
    AFingerOnBoxLightsItAtOnceAndItFadesAfterTheLift
  )
  {
    StandInsForFrame();
    Run(R"(
      glow = buttons.box.glow
      function glow:SetAlpha(alpha) self.alpha = alpha end
      looks = 1 -- a finger on Box
      Frame({}, 0.1, anchors, false, false, false))");
    EXPECT_NEAR(Num("return glow.alpha"), 0.4, 1e-6);
    Run("Frame({}, 0.1, anchors, false, false, false)");
    EXPECT_NEAR(Num("return glow.alpha"), 0.28, 1e-6) << "held, it pulses as FAF's";
    Run("looks = 0 Frame({}, 0.1, anchors, false, false, false)");
    EXPECT_NEAR(Num("return glow.alpha"), 0.16, 1e-6) << "lifted, it fades from where it was";
    Run("for i = 1, 2 do Frame({}, 0.1, anchors, false, false, false) end");
    EXPECT_EQ(Num("return glow.alpha"), 0.0);
  }
} // namespace
