// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// How the battle's panels slide (data/scfa/modules/lua/ui/game/panelmotion.lua) and how a window's parts unfold
// (data/scfa/modules/lua/ui/remaster/opening.lua).

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  [[nodiscard]] std::string LuaFile(
    const std::string& name
  )
  {
    std::ifstream in(name, std::ios::binary);
    EXPECT_TRUE(in.good()) << name;
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  }

  class LuaPanelMotion : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run(R"(
        moves, updated, now, flashes = true, true, 100, 0
        function GetSystemTimeSeconds() return now end
        function IsDestroyed(c) return c.destroyed == true end
        local Class = {}
        Class.__index = Class
        function Class:Transition(spec) self.ran = spec end
        function Class:SetHideTransition(spec) self.leave = spec end
        function Class:Hide() self.hidden = true self.left = self.leave end
        function Class:Show() self.hidden = false end
        function Class:IsHidden() return self.hidden == true end
        function Class:DisableHitTest() end
        function Class:Destroy() self.destroyed = true end
        function Class:SetNeedsFrameUpdate(on) self.needs = on end
        local function Var(value)
          return setmetatable({ value = value, Set = function(self, v) self.value = v end },
            { __call = function(self) return type(self.value) == 'function' and self.value() or self.value end })
        end
        function Control(x, y)
          return setmetatable({ Left = Var(x or 0), Top = Var(y or 0), Width = Var(200), Height = Var(100),
            Depth = Var(1) }, Class)
        end
        panel = Control(15, 0)
        economy = { GUI = { bg = panel },
          -- FAF's: a step a frame, and Hide at the end of the way out
          ToggleEconPanel = function(state)
            if nothing then return end
            local out = not panel:IsHidden()
            if not out then panel:Show() end
            panel:SetNeedsFrameUpdate(true)
            panel.OnFrame = function(self, delta)
              local left = self.Left() + (out and -1000 or 1000) * delta
              if out and left < -200 then left = -200 self:Hide() self:SetNeedsFrameUpdate(false) end
              if not out and left > 15 then left = 15 self:SetNeedsFrameUpdate(false) end
              self.Left:Set(left)
            end
          end }
        modules = {
          ['/lua/maui/bitmap.lua'] = { Bitmap = function() flashes = flashes + 1 return Control() end },
          ['/lua/ui/uiutil.lua'] = {},
          ['/scfa/modules/lua/ui/launcher/anim.lua'] = { Moves = function() return moves end },
          ['/scfa/modules/lua/ui/remaster/frame.lua'] = { Faction = function(name) return name end },
          ['/scfa/modules/lua/ui/remaster/glass.lua'] = { Px = function() return 1 end },
          ['/scfa/modules/lua/ui/remaster/remaster.lua'] = { Enabled = function() return updated end },
          ['/scfa/modules/lua/ui/remaster/vector.lua'] = { Palette = function() return { glow = 'g', core = 'c' } end,
            Parts = { Box = function() return '' end }, Paint = function() return '/picture' end },
          ['/lua/ui/game/economy.lua'] = economy,
        }
        function import(path) return modules[path] or {} end
        function Load(source)
          local env = setmetatable({}, { __index = _G })
          local module = assert(loadstring(source))
          setfenv(module, env)
          module()
          return env
        end
      )");
      Give("motionSource", LuaFile(SCFA_GAME_UI_LUA_DIR "/panelmotion.lua"));
      Give("openingSource", LuaFile(SCFA_GAME_UI_LUA_DIR "/../remaster/opening.lua"));
      Run("Motion = Load(motionSource) Motion.Install() Motion.Install()");
    }

    void Give(
      const char* const name,
      const std::string& text
    )
    {
      lua_pushlstring(L(), text.data(), text.size());
      lua_setglobal(L(), name);
    }
  };

  TEST_F(
    LuaPanelMotion,
    APanelIsWhereFafPutsItAtOnceAndGlidesAsDrawn
  )
  {
    Run(R"(
      economy.ToggleEconPanel()
      assert(panel:IsHidden() and panel.Left() == -200 and panel.needs == false)
      assert(panel.left and panel.left.x[1] == 215 and panel.left.x[2] == 0 and panel.left.ease == 'in')
      assert(panel.leave == nil) -- the whole interface hidden later goes at once
      assert(rawget(panel, 'Hide') == nil)
      economy.ToggleEconPanel()
      assert(not panel:IsHidden() and panel.Left() == 15)
      assert(panel.ran.x[1] == -215 and panel.ran.x[2] == 0 and panel.ran.notify)
      assert(flashes == 0)
      panel:OnTransitionDone(false)
      assert(flashes == 1 and panel.OnTransitionDone == nil)
    )");
  }

  TEST_F(
    LuaPanelMotion,
    WithReducedMotionThePanelIsJustThere
  )
  {
    Run(R"(
      moves = false
      economy.ToggleEconPanel()
      assert(panel:IsHidden() and panel.left == nil and panel.Left() == -200)
      economy.ToggleEconPanel()
      assert(not panel:IsHidden() and panel.ran == nil and panel.Left() == 15)
    )");
  }

  TEST_F(
    LuaPanelMotion,
    FafMovesItWhenTheLookIsOffOrNothingStarts
  )
  {
    Run(R"(
      updated = false
      economy.ToggleEconPanel()
      assert(not panel:IsHidden() and panel.Left() == 15 and panel.needs)
      panel:OnFrame(0.1)
      assert(panel.Left() == -85)
      updated, nothing = true, true
      economy.ToggleEconPanel()
      assert(panel.Left() == -85 and panel.ran == nil)
    )");
  }

  TEST_F(
    LuaPanelMotion,
    OnlyTheFirstDrawingOfAWindowUnfolds
  )
  {
    Run(R"(
      local Opening = Load(openingSource)
      local drawn = {}
      local canvas = { T = { core = 'c', glow = 'g' }, panel = Control(), Picture = function()
        local part = Control()
        table.insert(drawn, part)
        return part
      end }
      local function Unfolds()
        local title, look, label, second = Control(), Control(), Control(), Control()
        Opening.Title(canvas, title)
        Opening.Button(canvas, look, label)
        Opening.Button(canvas, second)
        return title.ran, look.ran, label.ran, second.ran
      end
      assert(not Unfolds()) -- a window that didn't say it opens
      Opening.Play(canvas, 600, 400)
      assert(table.getn(drawn) == 3) -- a light for each side and the sweep
      local title, look, label, second = Unfolds()
      assert(title.scalex[1] == 0.03 and look.delay == label.delay and second.delay > look.delay and look.delay > title.delay)
      -- a light goes at its end and the next stretch of the rim takes over
      drawn[1]:OnTransitionDone()
      assert(drawn[1].destroyed and table.getn(drawn) == 4)
      now = 101
      assert(not Unfolds()) -- drawn again later: nothing moves
      now, moves, canvas.opening, drawn = 100, false, nil, {}
      Opening.Play(canvas, 600, 400)
      assert(table.getn(drawn) == 0 and canvas.opening == nil)
    )");
  }

  TEST_F(
    LuaPanelMotion,
    ThePanelsSlideBackInWithTheInterface
  )
  {
    Run(R"(
      local other = Control(300, 0)
      modules['/lua/ui/game/unitview.lua'] = { controls = { bg = other } }
      panel:Hide()
      Motion.Return(function() panel:Show() end)
      assert(panel.ran and panel.ran.x[1] == -220 and panel.ran.x[2] == 0 and panel.ran.y[1] == 0)
      assert(other.ran == nil) -- it had not gone, so it stays where it is
      panel.ran = nil
      panel:Hide()
      Motion.Return(function() end) -- FAF kept it hidden
      assert(panel.ran == nil)
      moves = false
      Motion.Return(function() panel:Show() end)
      assert(not panel:IsHidden() and panel.ran == nil)
    )");
  }
} // namespace
