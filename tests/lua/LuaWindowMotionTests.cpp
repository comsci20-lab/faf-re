// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// How the updated look's windows in a battle leave and how their buttons light: Leave and PanelIn of
// data/scfa/modules/lua/ui/launcher/anim.lua, Lights and Press of data/scfa/modules/lua/ui/remaster/glass.lua.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaWindowMotion : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run(R"(
        reduced = false
        function LOG() end
        function HasCommandLineArg() return false end
        function GetSystemTimeSeconds() return 100 end
        function IsDestroyed(control) return control.destroyed == true end
        -- A control with the engine's transitions; End() ends the one that runs, as a later frame does.
        function Control(parent)
          local c = { parent = parent, hidden = false, alpha = 1 }
          function c:GetParent() return self.parent end
          function c:IsHidden() return self.hidden end
          function c:Show() self.hidden = false end
          function c:Hide()
            self.hidden = true
            if self.leave then self.running, self.leaving = self.leave, true end
          end
          function c:Destroy() self.destroyed = true end
          function c:SetHideTransition(spec) self.leave = spec end
          function c:Transition(spec)
            self.running, self.leaving = spec, false
            if spec.seconds == 0 then self.alpha = spec.alpha self.running = nil end
          end
          function c:End()
            local spec, leaving = self.running, self.leaving
            self.running = nil
            if spec and spec.alpha then self.alpha = type(spec.alpha) == 'table' and spec.alpha[2] or spec.alpha end
            if spec and spec.notify and self.OnTransitionDone then self:OnTransitionDone(leaving) end
          end
          function c:GetCurrentFocusControl() return typing end
          function c:AbandonFocus() typing = nil if self.OnLoseKeyboardFocus then self:OnLoseKeyboardFocus() end end
          return c
        end
        modules = {
          ['/lua/maui/bitmap.lua'] = { Bitmap = Control },
          ['/lua/maui/group.lua'] = { Group = Control },
          ['/lua/maui/layouthelpers.lua'] = { ScaleNumber = function(n) return n * 2 end },
          ['/lua/user/prefs.lua'] = { GetOption = function() return reduced end },
          ['/lua/ui/uiutil.lua'] = {},
          ['/scfa/modules/lua/ui/remaster/vector.lua'] = { Parts = {} },
        }
        function import(path) return modules[path] end
        function Load(source)
          local env = setmetatable({}, { __index = _G })
          local module = assert(loadstring(source))
          setfenv(module, env)
          module()
          return env
        end
      )");
      Give("animSource", "/anim.lua");
      Give("glassSource", "/../remaster/glass.lua");
      Run(R"(
        Anim = Load(animSource)
        modules['/scfa/modules/lua/ui/launcher/anim.lua'] = Anim
        Glass = Load(glassSource)
      )");
    }

    void Give(
      const char* const name,
      const std::string& file
    )
    {
      std::ifstream in(SCFA_LAUNCHER_LUA_DIR + file, std::ios::binary);
      ASSERT_TRUE(in.good()) << file;
      const std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
      lua_pushlstring(L(), text.data(), text.size());
      lua_setglobal(L(), name);
    }
  };

  TEST_F(
    LuaWindowMotion,
    AClosedWindowFadesOutAndIsGoneWhenTheFadeEnds
  )
  {
    Run("root = Control() Anim.Leave(root)");
    EXPECT_TRUE(Bool("return root.hidden and root.scfaLeaving and not root.destroyed"));
    Run("root:End()");
    EXPECT_TRUE(Bool("return root.destroyed"));
    // the game ended meanwhile and took it along
    Run(
      "root = Control() Anim.Leave(root) root.destroyed = true root.Destroy = function() error('twice') end root:End()"
    );
    // no motion: gone at once
    Run("reduced = true root = Control() Anim.Leave(root)");
    EXPECT_TRUE(Bool("return root.destroyed"));
  }

  TEST_F(
    LuaWindowMotion,
    AWindowHiddenAlreadyOrShownAgainWhileItLeavesIsGoneToo
  )
  {
    // the engine starts no transition for a control that is hidden already
    Run("root = Control() root.hidden = true root.Hide = function() end Anim.Leave(root)");
    EXPECT_TRUE(Bool("return root.destroyed"));
    // the engine asks OnHide first, and true keeps the control as it is
    Run("root = Control() Anim.Leave(root)");
    EXPECT_TRUE(Bool("return root:OnHide(false) and not root:OnHide(true)"));
  }

  TEST_F(
    LuaWindowMotion,
    ALeavingWindowGivesTheKeyboardBackAtOnce
  )
  {
    Run(R"(
      root = Control()
      edit = Control(Control(root))
      edit.OnLoseKeyboardFocus = function(self) typing = self end -- a field that takes it back
      typing = edit
      Anim.Leave(root)
    )");
    EXPECT_TRUE(Bool("return typing == nil"));
    // another window's field keeps it
    Run("other = Control(Control()) typing = other Anim.Leave(Control())");
    EXPECT_TRUE(Bool("return typing == other"));
  }

  TEST_F(
    LuaWindowMotion,
    APanelComesDownIntoItsPlace
  )
  {
    Run("panel = Control() Anim.PanelIn(panel)");
    EXPECT_TRUE(Bool("return panel.running.alpha[1] == 0 and panel.running.y[1] == -16 and panel.running.y[2] == 0"));
    Run("reduced = true panel = Control() Anim.PanelIn(panel)");
    EXPECT_TRUE(Bool("return panel.running == nil"));
  }

  TEST_F(
    LuaWindowMotion,
    AButtonsLooksChangePlacesUnderTheMouse
  )
  {
    Run("rest, lit = Control(), Control() Light = Glass.Lights(rest, lit)");
    EXPECT_TRUE(Bool("return lit.hidden and not rest.hidden"));
    Run("Light(true)");
    EXPECT_TRUE(Bool("return not lit.hidden and lit.running.alpha[1] == 0 and rest.running.alpha == 0"));
    Run("lit:End() rest:End()");
    EXPECT_TRUE(Bool("return not lit.hidden and rest.hidden and rest.alpha == 1"));
    Run("Light(false) lit:End() rest:End()");
    EXPECT_TRUE(Bool("return lit.hidden and not rest.hidden and lit.alpha == 1 and rest.alpha == 1"));
  }

  TEST_F(
    LuaWindowMotion,
    TheMouseComingBackTurnsAFadeRound
  )
  {
    Run(
      "rest, lit = Control(), Control() Light = Glass.Lights(rest, lit) Light(true) lit:End() rest:End() Light(false) "
      "Light(true)"
    );
    // from where it got to, not from dark
    EXPECT_TRUE(Bool("return lit.running.alpha == 1 and not lit.hidden and rest.running.alpha == 0"));
    Run("lit:End() rest:End()");
    EXPECT_TRUE(Bool("return not lit.hidden and rest.hidden"));
  }

  TEST_F(
    LuaWindowMotion,
    WithReduceMotionTheLooksChangeAtOnce
  )
  {
    Run("reduced = true rest, lit = Control(), Control() Light = Glass.Lights(rest, lit) Light(true)");
    EXPECT_TRUE(Bool("return not lit.hidden and rest.hidden and lit.running == nil and rest.running == nil"));
    Run("Light(false)");
    EXPECT_TRUE(Bool("return lit.hidden and not rest.hidden"));
    // turned on in the middle of a fade: nothing stays half faded
    Run("reduced = false Light(true) reduced = true Light(false)");
    EXPECT_TRUE(
      Bool("return lit.hidden and not rest.hidden and lit.alpha == 1 and rest.alpha == 1 and lit.running == nil")
    );
  }

  TEST_F(
    LuaWindowMotion,
    NoLookIsShownInAHiddenWindow
  )
  {
    Run(R"(
      window, rest, lit = Control(), Control(), Control()
      Light = Glass.Lights(rest, lit, window)
      window.hidden = true
      rest.hidden = true
      Light(true)
    )");
    EXPECT_TRUE(Bool("return lit.hidden and rest.hidden"));
    Run("Light(false)");
    EXPECT_TRUE(Bool("return lit.hidden and rest.hidden"));
  }

  TEST_F(
    LuaWindowMotion,
    APressDipsWhatIsShown
  )
  {
    Run("shown, hidden = Control(), Control() hidden.hidden = true Glass.Press(shown, hidden)");
    EXPECT_TRUE(Bool("return shown.running.scale[2] == 1 and hidden.running == nil"));
    Run("reduced = true shown = Control() Glass.Press(shown)");
    EXPECT_TRUE(Bool("return shown.running == nil"));
  }
} // namespace
