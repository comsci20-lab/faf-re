// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The lobby's glass buttons (data/scfa/modules/lua/ui/room/roomview.lua GlassButton) on the launcher's own buttons
// (ui/launcher/theme.lua) in both looks (ui/launcher/look.lua): their labels are light on the dark glass.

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
    std::ifstream in(std::string(SCFA_LAUNCHER_LUA_DIR) + name, std::ios::binary);
    EXPECT_TRUE(in.good()) << name;
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  }

  class LuaLobbyGlass : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      LoadLauncherLang();
      Run(R"(
        function LOG() end
        function DiskGetFileInfo() return false end
        platform = 'android'
        function ScfaProfile_Platform() return platform end
        glassDraws = true
        local function Noop() end
        local function Edge()
          return setmetatable({ Set = Noop }, { __call = function() return 0 end })
        end
        -- A control of any kind: it keeps its colour and text, and takes every other call.
        local function Control()
          local control = { Left = Edge(), Top = Edge(), Right = Edge(), Bottom = Edge(), Width = Edge(),
                            Height = Edge(), Depth = Edge() }
          function control:SetColor(color) self.color = color end
          function control:SetText(text) self.text = text end
          function control:IsHidden() return false end
          return setmetatable(control, { __index = function(_, key)
            return string.find(key, '^%u') and Noop or nil
          end })
        end
        local anyFunction = setmetatable({}, { __index = function() return Noop end })
        modules = {
          ['/lua/ui/uiutil.lua'] = { titleFont = 'title', CreateText = function(parent, text)
            local label = Control()
            label.text = text
            return label
          end },
          ['/lua/maui/layouthelpers.lua'] = setmetatable({ ScaleNumber = function(n) return n end },
                                                         { __index = anyFunction }),
          ['/lua/maui/bitmap.lua'] = { Bitmap = Control },
          ['/lua/maui/group.lua'] = { Group = Control },
          ['/lua/maui/edit.lua'] = {},
          ['/lua/user/prefs.lua'] = { GetOption = Noop },
          ['/scfa/modules/lua/ui/launcher/icons.lua'] = { Icons = {} },
          ['/scfa/modules/lua/ui/launcher/lang.lua'] = launcherLang,
          ['/scfa/modules/lua/ui/remaster/glass.lua'] = { TitleFont = 'title' },
          -- The remastered interface's pieces: none on an engine that can't draw them.
          ['/scfa/modules/lua/ui/remaster/frame.lua'] = { Attach = function(control, base)
            if glassDraws and string.find(base, '_over$') then
              lit = control -- the piece that carries a button's lit frame
              lit.frameStyle = base
            end
            return glassDraws and { style = base, Set = function(self, style) self.style = style end } or nil
          end },
        }
        function import(path) return modules[path] or {} end
        -- A module of the game's in an environment of its own, as its import makes it.
        function Load(source)
          local env = setmetatable({}, { __index = _G })
          local module = assert(loadstring(source))
          setfenv(module, env)
          module()
          return env
        end
      )");
      Give("lookSource", LuaFile("/look.lua"));
      Give("themeSource", LuaFile("/theme.lua"));
      Give("roomSource", LuaFile("/../room/roomview.lua") + "\nLobbyViewOfTheTest = LobbyView\n");
      Run(R"(
        -- The lobby's launch button in the look of `system`: the theme, the button and its label.
        function Launch(system, glass)
          platform = system
          modules['/scfa/modules/lua/ui/launcher/look.lua'] = Load(lookSource)
          theme = Load(themeSource)
          modules['/scfa/modules/lua/ui/launcher/theme.lua'] = theme
          local view = setmetatable({ glass = glass }, Load(roomSource).LobbyViewOfTheTest)
          button = theme.Button(theme.Rect(nil, 'ff000000'), 'Launch game', nil, 'primary', { width = 200 })
          view:GlassButton(button, false, 18, 'Launch Game')
          return button.text
        end
        -- The lobby's leave button, a way out on the red glass, in the look of `system`.
        function Leave(system, glass)
          platform = system
          modules['/scfa/modules/lua/ui/launcher/look.lua'] = Load(lookSource)
          theme = Load(themeSource)
          modules['/scfa/modules/lua/ui/launcher/theme.lua'] = theme
          local view = setmetatable({ glass = glass }, Load(roomSource).LobbyViewOfTheTest)
          button = theme.Button(theme.Rect(nil, 'ff000000'), 'Leave', nil, 'danger')
          view:GlassButton(button, true)
          return button.text
        end
      )");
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
    LuaLobbyGlass,
    TheAndroidLooksLaunchIsLightOnTheGlass
  )
  {
    EXPECT_EQ(Str("return Launch('android', 'uef').text"), "Launch Game");
    EXPECT_TRUE(Bool("return button.text.color == theme.Colors.text"));
    // Under the mouse and after it, greyed and free again.
    EXPECT_TRUE(Bool("button:Paint(true) return button.text.color == theme.Colors.text"));
    EXPECT_TRUE(Bool("button:Paint(false) return button.text.color == theme.Colors.text"));
    EXPECT_TRUE(Bool("button:SetEnabled(false) return button.text.color == theme.Colors.subtle"));
    EXPECT_TRUE(Bool("button:SetEnabled(true) return button.text.color == theme.Colors.text"));
  }

  TEST_F(
    LuaLobbyGlass,
    WithoutTheGlassItStaysDarkOnTheAccent
  )
  {
    // The updated look is off, or the renderer can't draw it: the button has its own fill, the light accent.
    EXPECT_EQ(Str("return Launch('android', nil).color"), "ff061014");
    EXPECT_EQ(Str("glassDraws = false return Launch('android', 'uef').color"), "ff061014");
    EXPECT_TRUE(Bool("return button.fill == theme.Colors.accentDeep"));
  }

  TEST_F(
    LuaLobbyGlass,
    TheDesktopLookKeepsItsLabel
  )
  {
    // The game menu's yellow, on the same glass.
    EXPECT_EQ(Str("return Launch('windows', 'uef').color"), "fff6f07c");
  }

  TEST_F(
    LuaLobbyGlass,
    LeaveIsTheGameMenusLightRedOnTheRedGlassInBothLooks
  )
  {
    EXPECT_EQ(Str("return Leave('android', 'uef').color"), "ffffb0a6");
    EXPECT_EQ(Str("return Leave('windows', 'uef').color"), "ffffb0a6");
    // Without the glass, Modern's own faint red fill keeps its red label.
    EXPECT_TRUE(Bool("return Leave('android', nil).color == theme.Colors.bad"));
  }

  TEST_F(
    LuaLobbyGlass,
    UnderTheMouseAGlassButtonShowsItsLitFrameAndNoWash
  )
  {
    Run("Launch('windows', 'uef')");
    EXPECT_TRUE(Bool("return lit.frameStyle == 'hbtn_over' and lit.lightOn == false"));
    EXPECT_TRUE(Bool("button:Paint(true) return lit.lightOn == true and button.over == true"));
    EXPECT_TRUE(Bool("button:Paint(false) return lit.lightOn == false"));
    // Greyed, it does not light.
    EXPECT_TRUE(Bool("button:SetEnabled(false) button:Paint(true) return lit.lightOn == false"));
    Run("Leave('windows', 'uef')");
    EXPECT_TRUE(Bool("button:Paint(true) return lit.frameStyle == 'hbtn_red_over' and lit.lightOn == true"));
  }
} // namespace
