// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Menu Settings' "Auto-open ICE debug panel" (data/scfa/lua/ui/lobby/lobby.lua): the network panel opens once with each
// multiplayer lobby screen, and only when the option is on.

#include <gtest/gtest.h>

#include "LuaLobbyHookSupport.h"

namespace
{
  class LuaLobbyIceDebug : public scfa_lua_tests::LuaLobbyHookFixture
  {
  protected:
    void SetUp() override
    {
      LuaLobbyHookFixture::SetUp();
      Run(R"(
        iceOption = true
        Prefs = { GetOption = function(key) if key == 'scfa_menu_ice_debug' then return iceOption end end }
        function Panels()
          local count = 0
          for _, command in lobbyCommands do
            if command == 'net_ShowPanel 1' then count = count + 1 end
          end
          return count
        end
      )");
    }
  };

  TEST_F(
    LuaLobbyIceDebug,
    ThePanelOpensOncePerLobbyScreen
  )
  {
    Run("CreateUI(8) CreateUI(8)");
    EXPECT_EQ(Num("return Panels()"), 1.0);
    Run("GUI = { uiCreated = true } CreateUI(8)");
    EXPECT_EQ(Num("return Panels()"), 2.0);
  }

  TEST_F(
    LuaLobbyIceDebug,
    NoPanelWithTheOptionOffOrInSinglePlayer
  )
  {
    Run("iceOption = false CreateUI(8)");
    EXPECT_EQ(Num("return Panels()"), 0.0);
    Run("iceOption = true singlePlayer = true GUI = { uiCreated = true } CreateUI(8)");
    EXPECT_EQ(Num("return Panels()"), 0.0);
  }
} // namespace
