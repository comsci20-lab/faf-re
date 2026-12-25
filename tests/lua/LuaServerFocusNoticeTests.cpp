// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Issue #796: the notice a server-game player gets when the game server keeps them on their own army (uimain.lua).

#include <fstream>
#include <iterator>
#include <string>

#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaServerFocusNotice : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run(R"(
        -- The hook's other blocks step aside for names the module already has.
        UpdateRejoinScreen = true
        OnDisplayScaleChanged = true
        OnServerGameQuiet = true
        function DiskGetFileInfo() return true end
        function EscapeHandler() end
        cheats = 'true'
        function SessionGetScenarioInfo() return {Options = {CheatsEnabled = cheats}} end
        printed = {}
        now = 100
        function LOG() end
        function GetSystemTimeSeconds() return now end
        function LOCF(text, a, b)
          local plain = string.gsub(text, '^<LOC [^>]*>', '')
          return string.format(plain, a, b)
        end
        function GetArmiesTable()
          return {armiesTable = {{nickname = 'Player 2'}, {nickname = 'Player 3'}, {name = 'ARMY_3'},
            {name = 'NEUTRAL_CIVILIAN'}, {name = 'ARMY_5'}}}
        end
        function import(path)
          if path == '/lua/ui/game/textdisplay.lua' then
            return {PrintToScreen = function(data) table.insert(printed, data) end}
          end
          error('unexpected import ' .. path)
        end
      )");
      std::ifstream in(std::string(SCFA_LAUNCHER_LUA_DIR) + "/../../../../lua/ui/uimain.lua", std::ios::binary);
      ASSERT_TRUE(in.good());
      Run(std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()});
    }
  };
} // namespace

TEST_F(
  LuaServerFocusNotice,
  NamesTheArmyThePlayerWasKeptFrom
)
{
  Run("OnServerFocusRefused(5, 2)");
  ASSERT_EQ(Num("return table.getn(printed)"), 1.0);
  const std::string text = Str("return printed[1].text");
  EXPECT_TRUE(scfa_lua_tests::Contains(text, "keeps you on your own army")) << text;
  EXPECT_TRUE(scfa_lua_tests::Contains(text, "Units spawned for ARMY_5 belong to ARMY_5")) << text;
  EXPECT_EQ(Str("return printed[1].location"), "centertop");

  // A player's army goes by their nickname.
  Run("now = now + 10 OnServerFocusRefused(1, 2)");
  EXPECT_TRUE(scfa_lua_tests::Contains(Str("return printed[2].text"), "Player 2")) << Str("return printed[2].text");
}

TEST_F(
  LuaServerFocusNotice,
  ShowsAtMostOnceInFiveSeconds
)
{
  // FAF's spawn menu asks again with every army clicked: one notice covers a burst of them.
  Run("OnServerFocusRefused(4, 2) now = now + 2 OnServerFocusRefused(5, 2)");
  EXPECT_EQ(Num("return table.getn(printed)"), 1.0);
  Run("now = now + 4 OnServerFocusRefused(5, 2)");
  EXPECT_EQ(Num("return table.getn(printed)"), 2.0);
}

TEST_F(
  LuaServerFocusNotice,
  SaysNothingWithoutCheatsOrToAnObserver
)
{
  // Without cheats a player can't ask for another army (only after the game, when the spawn menu is gone).
  Run("cheats = 'false' OnServerFocusRefused(5, 2)");
  EXPECT_EQ(Num("return table.getn(printed)"), 0.0);
  // An observer is kept on no army (0 here), whatever they ask.
  Run("cheats = 'true' OnServerFocusRefused(5, 0)");
  EXPECT_EQ(Num("return table.getn(printed)"), 0.0);
}
