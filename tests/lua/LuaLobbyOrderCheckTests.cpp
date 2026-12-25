// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The classic lobby's order stream check box (data/scfa/lua/ui/lobby/lobby.lua): the player's choice is saved, and a
// saved "off" sets net_CheckOrderStreams 0 when a later classic multiplayer lobby opens; a profile that never chose, or
// chose "on", keeps the engine's startup value (2 from /con stays 2).

#include <gtest/gtest.h>

#include "LuaLobbyHookSupport.h"

namespace
{
  class LuaLobbyOrderCheck : public scfa_lua_tests::LuaLobbyHookFixture
  {};

  TEST_F(
    LuaLobbyOrderCheck,
    ASavedChoiceIsSetWhenAMultiplayerLobbyOpens
  )
  {
    Run("lobbyPrefs.scfa_lobby_check_order_streams = false CreateUI(8)");
    EXPECT_EQ(Str("return table.concat(lobbyCommands, ',')"), "net_CheckOrderStreams 0");
  }

  TEST_F(
    LuaLobbyOrderCheck,
    WithoutAChoiceASavedOnOrInSinglePlayerTheEngineSettingStays
  )
  {
    Run("CreateUI(8)");
    EXPECT_EQ(Num("return table.getn(lobbyCommands)"), 0.0);
    Run("lobbyPrefs.scfa_lobby_check_order_streams = true CreateUI(8)");
    EXPECT_EQ(Num("return table.getn(lobbyCommands)"), 0.0);
    Run("singlePlayer = true lobbyPrefs.scfa_lobby_check_order_streams = false CreateUI(8)");
    EXPECT_EQ(Num("return table.getn(lobbyCommands)"), 0.0);
  }

  TEST_F(
    LuaLobbyOrderCheck,
    TheOptionsBoxStartsTickedAndSavesAndSetsTheChoice
  )
  {
    Run(R"(
      local function Size(value)
        local size = { value = value }
        function size:Set(v) self.value = v end
        return setmetatable(size, { __call = function(self) return self.value end })
      end
      GUI.lobbyOptionsDialog = { content = { Height = Size(310) }, Height = Size(310) }
      -- The menu scale slider grows the stock dialog to 370 before the order check adds its row.
      GUI.panel = { BitmapWidth = function() return 1024 end, BitmapHeight = function() return 768 end }
      function GUI:GetRootFrame() return { Width = self.panel.BitmapWidth, Height = self.panel.BitmapHeight } end
      local layout = lobbyImports['/lua/maui/layouthelpers.lua']
      layout.SetHeight = function(control, height) control.Height:Set(height) end
      layout.GetPixelScaleFactor = function() return 1 end
      layout.AtLeftTopIn = function(control, parent, x, y) control.y = y end
      function Slider()
        slider = { SetValue = function() end }
        return slider
      end
      LayoutHelpers = { ScaleNumber = function(n) return n end, AtLeftIn = function() end,
        AtBottomIn = function(control, parent, offset) control.bottom = parent.Height() - offset end }
      Tooltip.AddCheckboxTooltip = function() end
      UIUtil = {
        CreateText = function() hint = {} return hint end,
        SkinnableFile = function(path) return path end,
        CreateCheckbox = function(parent, texture, label)
          box = { label = label }
          function box:SetCheck(checked) self.checked = checked end
          return box
        end,
      }
      ShowLobbyOptionsDialog()
    )");
    EXPECT_TRUE(Bool("return box.checked == true"));
    EXPECT_EQ(Num("return GUI.lobbyOptionsDialog.content.Height()"), 402.0);
    EXPECT_EQ(Num("return GUI.lobbyOptionsDialog.Height()"), 402.0);
    EXPECT_EQ(Num("return slider.y"), 275.0);
    EXPECT_EQ(Num("return hint.y"), 305.0);
    EXPECT_EQ(Num("return box.bottom"), 345.0);
    Run("box:OnCheck(false)");
    EXPECT_TRUE(Bool("return lobbyPrefs.scfa_lobby_check_order_streams == false"));
    EXPECT_EQ(Str("return table.concat(lobbyCommands, ',')"), "net_CheckOrderStreams 0");
  }
} // namespace
