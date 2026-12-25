// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The classic lobby's windowed mode (data/scfa/lua/ui/lobby/lobby.lua): FAF's SetWindowedLobby goes through Windowed
// Menu & Lobby (windowedmenu.lua), a new lobby applies that choice, and a launch the server refused goes back to it.

#include <gtest/gtest.h>

#include "LuaLobbyHookSupport.h"

namespace
{
  class LuaLobbyWindowed : public scfa_lua_tests::LuaLobbyHookFixture
  {
  protected:
    const char* BeforeHook() const override
    {
      return R"(
        menuCalls = {}
        lobbyImports['/scfa/lua/ui/translation.lua'] = { Reset = function() end }
        lobbyImports['/scfa/modules/lua/ui/windowedmenu.lua'] = {
          SyncOption = function() table.insert(menuCalls, 'sync') end,
          Apply = function(windowed) table.insert(menuCalls, 'apply ' .. tostring(windowed)) end,
          ApplyIfInMenu = function() table.insert(menuCalls, 'menu') end,
        }
        function SetWindowedLobby(windowed) table.insert(menuCalls, 'faf ' .. tostring(windowed)) end
        function ReallyCreateLobby() SetWindowedLobby(false) end
        function AddChatText(text) chat = text end
      )";
    }
  };

  TEST_F(
    LuaLobbyWindowed,
    FafsSwitchGoesThroughWindowedMenu
  )
  {
    Run("SetWindowedLobby(true)");
    EXPECT_EQ(Str("return table.concat(menuCalls, ',')"), "sync,apply true");
  }

  TEST_F(
    LuaLobbyWindowed,
    ANewLobbyAppliesTheStoredChoice
  )
  {
    Run("ReallyCreateLobby()");
    EXPECT_EQ(Str("return table.concat(menuCalls, ',')"), "sync,apply false,menu");
  }

  TEST_F(
    LuaLobbyWindowed,
    ARefusedLaunchGoesBackToTheStoredChoice
  )
  {
    Run("gameInfo.PlayerOptions.pairs = function() end ServerLaunchRefused('refused')");
    EXPECT_EQ(Str("return table.concat(menuCalls, ',')"), "menu");
    EXPECT_EQ(Str("return chat"), "refused");
  }
} // namespace
