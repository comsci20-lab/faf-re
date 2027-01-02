// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// A lobby on a game server plays no sim mods (data/scfa/lua/ui/lobby/lobby.lua): the host's sim mods are off for the
// game, the chat says which once, and a joiner without them isn't turned away (FAF's HostUtils.UpdateMods). Elsewhere
// FAF's own check stands.

#include <gtest/gtest.h>

#include "LuaLobbyHookSupport.h"

namespace
{
  class LuaLobbyServerMods : public scfa_lua_tests::LuaLobbyHookFixture
  {
  protected:
    const char* BeforeHook() const override
    {
      // FAF's UpdateMods, cut to what decides a kick: without a joiner the game's sim mods become the host's; with
      // one, the host's that the joiner has too, and a game whose mods differ from those turns the joiner away.
      return R"(
        if not table.empty then table.empty = function(t) return next(t) == nil end end
        chat = {}
        kicked = nil
        joinerMods = {}
        function AddChatText(text) table.insert(chat, text) end
        selectedSimMods = { ['prebuilt-uid'] = true }
        selectedUIMods = { ['ui-uid'] = true }
        gameInfo.GameMods = { ['prebuilt-uid'] = true }
        Mods = { GetGameMods = function() return { { uid = 'prebuilt-uid', name = 'Prebuild improved' } } end }
        -- FAF's ApplyGameSettings and OnModsChanged: the first sets the game's mods, only the second the choice of mods.
        chosen, options = { ['old-uid'] = true, ['ui-uid'] = true }, {}
        function ApplyGameSettings(settings)
          options = settings.GameOptions
          selectedSimMods = settings.GameMods
          HostUtils.UpdateMods()
          UpdateGame()
        end
        function OnModsChanged(simMods, uiMods)
          if not simMods then return end
          selectedSimMods, selectedUIMods, chosen = simMods, uiMods, {}
          for id in simMods do chosen[id] = true end
          for id in uiMods do chosen[id] = true end
          HostUtils.UpdateMods()
        end
        HostUtils = {
          UpdateMods = function(newPlayerID)
            local newmods = {}
            for id in selectedSimMods do
              if not newPlayerID or joinerMods[id] then newmods[id] = true end
            end
            if not newPlayerID then
              gameInfo.GameMods = newmods
            elseif next(gameInfo.GameMods) ~= next(newmods) then
              kicked = newPlayerID
            end
          end,
        }
      )";
    }
  };

  TEST_F(
    LuaLobbyServerMods,
    OnAGameServerTheHostsSimModsAreOffAndNobodyIsTurnedAway
  )
  {
    Run("ServerLobbySession = true UpdateGame() HostUtils.UpdateMods('20', 'Bo')");
    EXPECT_EQ(Str("return tostring(kicked)"), "nil");
    EXPECT_EQ(Num("return table.getn(chat)"), 1.0);
    EXPECT_EQ(Str("return chat[1]"), "A game on a game server runs no sim mods; off for this game: Prebuild improved");
    EXPECT_TRUE(Bool("return next(selectedSimMods) == nil"));
    EXPECT_TRUE(Bool("return next(gameInfo.GameMods) == nil"));
    EXPECT_TRUE(Bool("return selectedUIMods['ui-uid'] == true"));

    // The host picks the mod again: off again, and the chat doesn't repeat itself in the same lobby.
    Run(
      "selectedSimMods = { ['prebuilt-uid'] = true } OnModsChanged() HostUtils.UpdateMods() HostUtils.UpdateMods('30')"
    );
    EXPECT_EQ(Str("return tostring(kicked)"), "nil");
    EXPECT_EQ(Num("return table.getn(chat)"), 1.0);
  }

  TEST_F(
    LuaLobbyServerMods,
    AServerThatPlaysSimModsKeepsThem
  )
  {
    Run("ServerLobbySession = true ServerLobbySimMods = true UpdateGame() HostUtils.UpdateMods('20', 'Bo')");
    EXPECT_EQ(Str("return tostring(kicked)"), "20");
    EXPECT_EQ(Num("return table.getn(chat)"), 0.0);
    EXPECT_TRUE(Bool("return selectedSimMods['prebuilt-uid'] == true"));
  }

  TEST_F(
    LuaLobbyServerMods,
    APeerToPeerLobbyKeepsFafsCheck
  )
  {
    Run("UpdateGame() HostUtils.UpdateMods('20', 'Bo')");
    EXPECT_EQ(Str("return tostring(kicked)"), "20");
    EXPECT_EQ(Num("return table.getn(chat)"), 0.0);
    EXPECT_TRUE(Bool("return selectedSimMods['prebuilt-uid'] == true"));
  }

  /**
   * FAF's launch keeps only the options of chosen mods (Mods.GetSelectedMods), and the mod windows show those.
   */
  TEST_F(
    LuaLobbyServerMods,
    APresetsModsBecomeTheChosenOnes
  )
  {
    Run("UpdateGame() ApplyGameSettings({ GameOptions = { Interval = 120 }, GameMods = { ['preset-uid'] = true } })");
    EXPECT_TRUE(Bool("return gameInfo.GameMods['preset-uid'] == true and options.Interval == 120"));
    EXPECT_TRUE(Bool("return chosen['preset-uid'] == true and chosen['old-uid'] == nil"));
    EXPECT_TRUE(Bool("return chosen['ui-uid'] == true")) << "the player's interface mods stay";
  }

  TEST_F(
    LuaLobbyServerMods,
    APresetOnAServerWithoutSimModsLeavesTheChoice
  )
  {
    Run("ServerLobbySession = true UpdateGame() ApplyGameSettings({ GameMods = { ['preset-uid'] = true } })");
    EXPECT_TRUE(Bool("return next(gameInfo.GameMods) == nil"));
    EXPECT_TRUE(Bool("return chosen['old-uid'] == true and chosen['preset-uid'] == nil"));
  }
} // namespace
