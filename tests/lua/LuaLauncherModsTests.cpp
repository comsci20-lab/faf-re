// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. Source-available; see LICENSE.
// The launcher's Mods page (data/scfa/modules/lua/ui/launcher/modspage.lua) without the launcher: which installed mods
// its local tab lists for a type (All, UI, Sim) and a search, and in what order.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaLauncherMods : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      const std::string path = std::string(SCFA_LAUNCHER_LUA_DIR) + "/modspage.lua";
      std::ifstream in(path, std::ios::binary);
      ASSERT_TRUE(in.good()) << path;
      const std::string source{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
      Run(
        R"(
        function LOG() end
        function import(path)
          if path == '/scfa/modules/lua/ui/launcher/theme.lua' then
            return { Colors = {}, Scale = function(n) return n end }
          end
          return {}
        end
        installed = {
          ['uid-hud'] = { name = 'Supreme HUD', author = 'Ann', ui_only = true },
          ['uid-eco'] = { name = 'eco manager', author = 'Bo', ui_only = true },
          ['uid-bal'] = { name = 'Balance Patch', author = 'Ann', ui_only = false },
          ['uid-new'] = { name = 'New Units', author = 'Cy' },
        }
        function Names(modType, filter)
          local names = {}
          for _, mod in InstalledMatching(installed, modType, filter) do
            table.insert(names, mod.name .. '=' .. mod.key)
          end
          return table.concat(names, ',')
        end)"
      );
      Run(source);
    }
  };

  TEST_F(
    LuaLauncherMods,
    AllListsEveryInstalledModByNameWhateverItsCase
  )
  {
    EXPECT_EQ(
      Str("return Names('', '')"), "Balance Patch=uid-bal,eco manager=uid-eco,New Units=uid-new,Supreme HUD=uid-hud"
    );
  }

  TEST_F(
    LuaLauncherMods,
    UiAndSimSplitByUiOnlyAndAModWithoutTheFieldIsSim
  )
  {
    EXPECT_EQ(Str("return Names('UI', '')"), "eco manager=uid-eco,Supreme HUD=uid-hud");
    EXPECT_EQ(Str("return Names('SIM', '')"), "Balance Patch=uid-bal,New Units=uid-new");
  }

  TEST_F(
    LuaLauncherMods,
    TheSearchMatchesNameOrAuthorWithinTheType
  )
  {
    EXPECT_EQ(Str("return Names('', 'ann')"), "Balance Patch=uid-bal,Supreme HUD=uid-hud");
    EXPECT_EQ(Str("return Names('UI', 'ann')"), "Supreme HUD=uid-hud");
    EXPECT_EQ(Str("return Names('SIM', 'units')"), "New Units=uid-new");
    EXPECT_EQ(Str("return Names('UI', 'units')"), "");
  }
} // namespace
