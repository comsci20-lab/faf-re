// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The launcher's icons (data/scfa/modules/lua/ui/launcher/icons.lua): every icon the UI's Lua (launcher, room view,
// in-game menus) names is drawn, and leaving the game doesn't use the sign-out icon.

#include <filesystem>
#include <fstream>
#include <iterator>
#include <regex>
#include <set>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  std::string ReadFile(
    const std::filesystem::path& path
  )
  {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  }

  std::string ReadLauncherFile(
    const std::string& name
  )
  {
    return ReadFile(std::filesystem::path(SCFA_LAUNCHER_LUA_DIR) / name);
  }

  class LuaLauncherIcons : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      const std::string icons = ReadLauncherFile("icons.lua");
      ASSERT_FALSE(icons.empty());
      Run(icons);
    }
  };

  TEST_F(
    LuaLauncherIcons,
    EveryIconTheUiNamesIsDrawn
  )
  {
    // A button's icon option, an Icon(parent, 'name'), a SetIconName and a rail entry ({ 'icon', Mark('Label'), ... }),
    // in every Lua file under data/scfa/modules/lua/ui (the launcher's folder and its siblings).
    const std::regex uses(
      R"(icon = '([A-Za-z]+)'|Icon\([A-Za-z.]+, '([A-Za-z]+)'|SetIconName\('([A-Za-z]+)'\)|\{ '([A-Za-z]+)', (?:Mark\()?'[A-Z][A-Za-z ]*'\)?, function)"
    );
    const std::filesystem::path ui = std::filesystem::path(SCFA_LAUNCHER_LUA_DIR).parent_path();
    std::set<std::string> names;
    std::size_t files = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(ui)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".lua") {
        continue;
      }
      ++files;
      const std::string text = ReadFile(entry.path());
      for (std::sregex_iterator it(text.begin(), text.end(), uses), end; it != end; ++it) {
        for (std::size_t group = 1; group <= 4; ++group) {
          if ((*it)[group].matched) {
            EXPECT_TRUE(Bool("return type(Icons['" + (*it)[group].str() + "']) == 'string'"))
              << (*it)[group].str() << " in " << entry.path().filename().string();
            names.insert((*it)[group].str());
          }
        }
      }
    }
    EXPECT_GT(files, 30u);
    EXPECT_GT(names.size(), 30u);
  }

  TEST_F(
    LuaLauncherIcons,
    ExitUsesThePowerIconNotSignOuts
  )
  {
    const std::string launcher = ReadLauncherFile("launcher.lua");
    // The hosted menu returns to the room. The normal launcher still exits the game.
    EXPECT_TRUE(
      std::regex_search(
        launcher,
        std::regex(R"(launcher:Exit\(\) end, 'ghost',\s*\{ icon = launcher.hosted and 'arrowLeft' or 'power')")
      )
    );
    EXPECT_NE(launcher.find("{ 'power', Mark('Exit'), function() launcher:Exit() end }"), std::string::npos);
    EXPECT_TRUE(Bool("return Icons.power ~= nil and Icons.power ~= Icons.logout"));
  }
} // namespace
