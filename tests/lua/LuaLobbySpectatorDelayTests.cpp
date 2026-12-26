// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The lobby option Spectator Delay (data/scfa/lua/ui/lobby/lobbyoptions.lua): 10 minutes unless the host picks another,
// in the list of a lobby on a game server before the lobby opens there (FAF's lobby sets the host's options from the
// list as it opens), and not in any other lobby's.

#include <fstream>
#include <iterator>
#include <string>

#include <gtest/gtest.h>

#include "LuaLobbyHookSupport.h"

namespace
{
  class LuaLobbySpectatorDelay : public scfa_lua_tests::LuaLobbyHookFixture
  {
  protected:
    const char* BeforeHook() const override
    {
      return R"(
        opened = {}
        function OptionAt()
          for index, option in globalOpts do
            if option.key == 'ScfaSpectatorDelay' then return index end
          end
          return 0
        end
        function InitLobbyComm(protocol, port) table.insert(opened, OptionAt() > 0) with = protocol .. port end
      )";
    }

    void SetUp() override
    {
      LuaLobbyHookFixture::SetUp();
      Run("globalOpts = { { key = 'FAFs own' } }");
      LoadOptions();
      Run("lobbyImports['/lua/ui/lobby/lobbyoptions.lua'] = { ScfaSpectatorDelayOption = ScfaSpectatorDelayOption }");
      Run("warned = {} WARN = function(...) table.insert(warned, arg[1]) end");
    }

    void TearDown() override
    {
      EXPECT_EQ(Num("return table.getn(warned)"), 0.0); // the hook reports its errors as warnings
      LuaLobbyHookFixture::TearDown();
    }

    /** scfa-re's options, as the engine appends them to FAF's. */
    void LoadOptions()
    {
      std::ifstream in(std::string(SCFA_HOOK_LUA_DIR) + "/ui/lobby/lobbyoptions.lua", std::ios::binary);
      ASSERT_TRUE(in.good());
      Run(std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()});
    }
  };

  TEST_F(
    LuaLobbySpectatorDelay,
    OnlyALobbyOnAGameServerHasIt
  )
  {
    EXPECT_EQ(Num("return OptionAt()"), 0.0);
    Run("InitLobbyComm('UDP', 6112)");
    EXPECT_EQ(Str("return with"), "UDP6112");
    Run("ServerLobbySession = true InitLobbyComm('UDP', 1) InitLobbyComm('UDP', 1)");
    EXPECT_EQ(
      Num("local n = 0 for _, o in globalOpts do if o.key == 'ScfaSpectatorDelay' then n = n + 1 end end return n"), 1.0
    );
    Run("ServerLobbySession = nil InitLobbyComm('UDP', 1)");
    EXPECT_EQ(Num("return OptionAt()"), 0.0);
    EXPECT_TRUE(Bool("return not opened[1] and opened[2] and opened[3] and not opened[4]"));
    EXPECT_EQ(Str("return globalOpts[1].key"), "FAFs own");
  }

  TEST_F(
    LuaLobbySpectatorDelay,
    TenMinutesUnlessTheHostPicksAnother
  )
  {
    Run("ScfaSpectatorDelayOption(true) option = globalOpts[OptionAt()]");
    EXPECT_EQ(Str("return option.values[option.default].key"), "600");
    EXPECT_EQ(Str("return option.values[option.default].text"), "10 minutes");
    EXPECT_EQ(Str("return option.values[1].key"), "0");
    // Seconds as text, each once: what the server reads and the dashboard sends.
    EXPECT_TRUE(Bool(R"(
      local seen = {}
      for _, value in option.values do
        if type(value.key) ~= 'string' or not tonumber(value.key) or seen[value.key] or not value.help then
          return false
        end
        seen[value.key] = true
      end
      return true
    )"));
  }

  TEST_F(
    LuaLobbySpectatorDelay,
    TheServersListOfSettingsHasIt
  )
  {
    Run("globalOpts = {} ServerProgramSettings = true");
    LoadOptions();
    EXPECT_GT(Num("return OptionAt()"), 0.0);
  }
} // namespace
