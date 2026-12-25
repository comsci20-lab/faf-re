// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The options model of the launcher's page and the game's options window (data/scfa/modules/lua/ui/launcher/
// optionspage.lua, Model): an apply says in the log which options it changed and to what, so that a log shows what a
// player changed before the game behaved otherwise.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  using LuaLauncherOptionsLog = scfa_lua_tests::LuaFixture;

  [[nodiscard]] std::string ReadLuaFile(
    const std::string& path
  )
  {
    std::ifstream in(path, std::ios::binary);
    EXPECT_TRUE(in.good()) << path;
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  }

  TEST_F(
    LuaLauncherOptionsLog,
    AnApplyNamesTheOptionsItChangedWithTheirValues
  )
  {
    LoadLauncherLang();
    Run(R"LUA(
      function noop() end
      saved = { shadow_quality = 'low', fidelity = 1, vsync = 'on' }
      logic = { GetCurrent = function() return saved end, SetSummonVerifyDialogCallback = noop,
                SetSummonRestartDialogCallback = noop, SetCurrent = function(values) saved = values end }
      function import(path)
          if path == '/lua/options/optionsLogic.lua' then return logic end
          if path == '/scfa/modules/lua/ui/launcher/lang.lua' then return launcherLang end
          return setmetatable({}, { __index = function() return noop end })
      end
      function GetFrame() return {} end
      logged = {}
      function LOG(text) table.insert(logged, text) end
      function WARN(text) warned = text end
    )LUA");
    Run(ReadLuaFile(std::string(SCFA_LAUNCHER_LUA_DIR) + "/optionspage.lua") + R"LUA(
      local window = { data = {}, Paint = noop }
      Model(window)
      window:Load()
      window.pending.shadow_quality = 'high'
      window.pending.fidelity = 2
      window:Apply()
      -- Nothing changed since: the count alone.
      window:Apply()
      -- A value set back to the saved one is no change.
      window.pending.vsync = 'off'
      window.pending.vsync = 'on'
      window:Apply()
    )LUA");
    EXPECT_EQ(Str("return tostring(warned)"), "nil");
    EXPECT_EQ(Num("return table.getn(logged)"), 3.0);
    EXPECT_EQ(Str("return logged[1]"), "LAUNCHER: options applied (2 changed: fidelity=2, shadow_quality=high)");
    EXPECT_EQ(Str("return logged[2]"), "LAUNCHER: options applied (0 changed)");
    EXPECT_EQ(Str("return logged[3]"), "LAUNCHER: options applied (0 changed)");
  }
} // namespace
