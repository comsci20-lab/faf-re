// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The options Display mode and Resolution (issue #1113): data/scfa/modules/lua/ui/screenmode.lua, and the rows that
// data/scfa/lua/options/options.lua puts in the place of FAF's Primary Adapter.

#include <cstddef>
#include <fstream>
#include <iterator>
#include <string>

#include <gtest/gtest.h>

#include "LuaTestSupport.h"
#include "ScreenModeModule.h"

namespace
{
  class LuaScreenMode : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run(R"(
        prefs, executed, menu = {}, {}, {}
        profile = {}
        function table.copy(from)
          local out = {}
          for key, value in from do out[key] = value end
          return out
        end
        function GetPreference(key) return prefs[key] end
        function SetPreference(key, value) prefs[key] = value end
        function ConExecute(command) table.insert(executed, command) end
        function GetDisplayScale() return 1 end
        function ConTextMatches(command) return { command } end
        function WARN() end
        function import(path)
          if path == '/scfa/modules/lua/ui/screenmode.lua' then return ScreenMode end
          if path == '/scfa/modules/lua/ui/windowedmenu.lua' then
            return { OnPrimaryAdapterChanged = function(mode) table.insert(menu, mode) end }
          end
          if path == '/lua/user/prefs.lua' then
            return { GetFromCurrentProfile = function(field) return profile[field] end }
          end
          return { Steps = { 1, 2 } }
        end
        -- What the engine was told since the last look, in one line.
        function Told()
          local out = ''
          for _, command in executed do out = out .. command .. '; ' end
          executed = {}
          return out
        end
        -- The three keys, in one line.
        function Keys(options)
          return tostring(options.display_mode) .. ' ' .. tostring(options.picture_resolution) .. ' '
            .. tostring(options.primary_adapter)
        end)");
      Run(scfa_lua_tests::ScreenModeModule());
    }

    /**
     * The Video tab with the rows of options.lua, and what FAF's SetCurrent does with them (optionslogic.lua): `Ask`
     * applies a choice over the profile's options, `Undo` is the answer to "keep this mode?".
     */
    void LoadRows()
    {
      std::ifstream in(std::string(SCFA_HOOK_LUA_DIR) + "/options/options.lua", std::ios::binary);
      ASSERT_TRUE(in.good());
      // Up to the end of the block that adds the two rows.
      const std::string hook{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
      const std::size_t rows = hook.find("-- Issue #566: where and on which card");
      ASSERT_NE(rows, std::string::npos);
      const std::size_t end = hook.find("\nend", rows);
      ASSERT_NE(end, std::string::npos);
      Run(R"(
        options = { video = { items = {
          { key = 'vsync' }, { key = 'primary_adapter', custom = { states = {} } }, { key = 'secondary_adapter' },
        } } })");
      Run(hook.substr(0, end + 4));
      Run(R"(
        function Row(key)
          for _, item in options.video.items do
            if item.key == key then return item end
          end
        end
        local wanted, changed, before
        local function Save()
          for _, key in changed do Row(key).set(key, wanted[key], false) end
          profile.options = table.copy(wanted)
        end
        function Ask(choice)
          before, wanted, changed = profile.options, table.copy(profile.options), {}
          for key, value in choice do wanted[key] = value end
          ScreenMode.Begin(wanted, before)
          for _, item in { Row('display_mode'), Row('picture_resolution') } do
            if item.ignore(wanted[item.key]) then
              wanted[item.key] = item.ignore(before[item.key]) or before[item.key]
            elseif wanted[item.key] ~= before[item.key] then
              table.insert(changed, item.key)
            end
          end
          Save()
        end
        function Undo()
          for _, key in changed do wanted[key] = before[key] end
          Save()
        end)");
    }
  };

  /**
   * The same profiles as in DefaultSizeTests.cpp (ScreenMode): the start and the options' Lua read them alike.
   */
  TEST_F(
    LuaScreenMode,
    AProfileReadsAsItsTwoOptionsUnlessAnotherBuildChangedIt
  )
  {
    struct Case
    {
      const char* options;
      const char* text;
      const char* keys;
    };
    constexpr Case cases[] = {
      // no profile yet, and one that a start with /windowed made
      {"{}", "fullscreen", "fullscreen display borderless"},
      {"{ primary_adapter = 'overridden', display_mode = 'overridden', picture_resolution = 'overridden' }",
       "fullscreen",
       "fullscreen display borderless"},
      // an older profile
      {"{ primary_adapter = 'windowed' }", "windowed", "windowed display windowed"},
      {"{ primary_adapter = 'borderless' }", "borderless", "borderless display borderless"},
      {"{ primary_adapter = '1920,1080,144' }", "1920,1080,144", "fullscreen 1920,1080,144 1920,1080,144"},
      {"{ primary_adapter = '1024,768,60' }", "fullscreen", "fullscreen display borderless"},
      {"{ primary_adapter = '1024,768,0' }", "1024,768,0", "fullscreen 1024,768,0 1024,768,0"},
      // the options
      {"{ primary_adapter = 'windowed', display_mode = 'windowed', picture_resolution = '1920,1080,144' }",
       "windowed",
       "windowed 1920,1080,144 windowed"},
      {"{ primary_adapter = 'borderless', display_mode = 'fullscreen', picture_resolution = 'display' }",
       "fullscreen",
       "fullscreen display borderless"},
      {"{ primary_adapter = '1920,1080,144', display_mode = 'borderless', picture_resolution = '1920,1080,144' }",
       "borderless,1920,1080,144",
       "borderless 1920,1080,144 1920,1080,144"},
      {"{ primary_adapter = '1024,768,60', display_mode = 'fullscreen', picture_resolution = '1024,768,60' }",
       "1024,768,60",
       "fullscreen 1024,768,60 1024,768,60"},
      {"{ display_mode = 'borderless', picture_resolution = '1920,1080,144' }",
       "borderless,1920,1080,144",
       "borderless 1920,1080,144 1920,1080,144"},
      // changed by FAF's game or an older build since
      {"{ primary_adapter = 'windowed', display_mode = 'fullscreen', picture_resolution = '1920,1080,144' }",
       "windowed",
       "windowed display windowed"},
      {"{ primary_adapter = '1280,720,60', display_mode = 'windowed', picture_resolution = '1920,1080,144' }",
       "1280,720,60",
       "fullscreen 1280,720,60 1280,720,60"},
      {"{ primary_adapter = 'borderless', display_mode = 'windowed', picture_resolution = 'display' }",
       "borderless",
       "borderless display borderless"},
      // damaged
      {"{ primary_adapter = '1920,1080,144', display_mode = 'full', picture_resolution = '1920,1080,144' }",
       "1920,1080,144",
       "fullscreen 1920,1080,144 1920,1080,144"},
      {"{ primary_adapter = 3, display_mode = {}, picture_resolution = true }",
       "fullscreen",
       "fullscreen display borderless"},
    };
    for (const Case& profile : cases) {
      Run(std::string("held = ") + profile.options);
      EXPECT_EQ(Str("return ScreenMode.Text(ScreenMode.Read(held))"), profile.text) << profile.options;
      Run("ScreenMode.Settle(held)");
      EXPECT_EQ(Str("return Keys(held)"), profile.keys) << profile.options;
      EXPECT_EQ(Str("return ScreenMode.Text(ScreenMode.Read(held))"), profile.text) << "settled: " << profile.options;
      EXPECT_FALSE(Bool("return ScreenMode.Settle(held)")) << profile.options;
    }
    // A window of an older profile keeps the resolution that Alt+Enter would go back to.
    Run("prefs.scfa_fullscreen_mode = '1920,1080,144' held = { primary_adapter = 'windowed' } ScreenMode.Settle(held)");
    EXPECT_EQ(Str("return Keys(held)"), "windowed 1920,1080,144 windowed");
  }

  TEST_F(
    LuaScreenMode,
    ATextAndItsTwoOptionsAreTheSame
  )
  {
    for (const char* text :
         {"windowed", "fullscreen", "borderless", "1920,1080,0", "1024,768,0", "borderless,1920,1080,144"}) {
      EXPECT_EQ(Str(std::string("return ScreenMode.Text(ScreenMode.FromText('") + text + "'))"), text);
    }
    for (const char* nothing : {"nil", "''", "'overridden'", "'abc'", "3", "'1024,768,60'"}) {
      EXPECT_EQ(Str(std::string("return ScreenMode.Text(ScreenMode.FromText(") + nothing + "))"), "fullscreen");
    }
    EXPECT_EQ(Str("return ScreenMode.Text(ScreenMode.FromText('borderless,abc'))"), "borderless");
  }

  TEST_F(
    LuaScreenMode,
    TwoRowsStandWhereTheGamesOneStood
  )
  {
    LoadRows();
    Run(R"(
      at = {}
      for index, item in options.video.items do at[item.key] = index end)");
    EXPECT_TRUE(Bool("return at.primary_adapter == nil"));
    EXPECT_TRUE(Bool("return at.display_monitor < at.display_mode")) << "the game moves there first";
    EXPECT_TRUE(Bool("return at.picture_resolution == at.display_mode + 1"));
    EXPECT_TRUE(Bool("return at.vsync < at.display_monitor and at.picture_resolution < at.secondary_adapter"));
    EXPECT_EQ(
      Str("return Row('display_mode').default .. ' ' .. Row('picture_resolution').default"), "fullscreen display"
    );
    // While the command line sets the mode, a new profile never saves a resolution that nobody chose.
    EXPECT_EQ(Str("return Row('display_mode').ignore('overridden')"), "fullscreen");
    EXPECT_EQ(Str("return Row('picture_resolution').ignore('overridden')"), "display");
    EXPECT_TRUE(Bool("return Row('display_mode').ignore('windowed') == nil"));
    EXPECT_TRUE(Bool("return Row('picture_resolution').ignore('1920,1080,60') == nil"));
  }

  TEST_F(
    LuaScreenMode,
    TheEngineIsToldEachModeOnce
  )
  {
    LoadRows();
    Run(
      "profile.options = { display_mode = 'fullscreen', picture_resolution = 'display', primary_adapter = 'borderless' "
      "}"
    );
    Run("Ask({ display_mode = 'borderless', picture_resolution = '1920,1080,144' })");
    EXPECT_EQ(Str("return Told()"), "SC_PrimaryAdapter borderless,1920,1080,144; SC_SecondaryAdapter false; ");
    EXPECT_EQ(Str("return Keys(profile.options)"), "borderless 1920,1080,144 1920,1080,144");
    // The player doesn't keep it.
    Run("Undo()");
    EXPECT_EQ(Str("return Told()"), "SC_PrimaryAdapter fullscreen; SC_SecondaryAdapter false; ");
    EXPECT_EQ(Str("return Keys(profile.options)"), "fullscreen display borderless");
    // Both modes have the same primary_adapter.
    Run("Ask({ display_mode = 'borderless' })");
    EXPECT_EQ(Str("return Told()"), "SC_PrimaryAdapter borderless; SC_SecondaryAdapter false; ");
    EXPECT_EQ(Str("return Keys(profile.options)"), "borderless display borderless");
    Run("Ask({ display_mode = 'windowed' })");
    EXPECT_EQ(Str("return Told()"), "SC_PrimaryAdapter windowed; SC_SecondaryAdapter true; ");
    EXPECT_EQ(Str("return menu[table.getn(menu)]"), "windowed");
    // In a window a resolution is only kept: each command resets the device.
    Run("Ask({ picture_resolution = '1280,720,144' })");
    EXPECT_EQ(Str("return Told()"), "");
    EXPECT_EQ(Str("return Keys(profile.options)"), "windowed 1280,720,144 windowed");
    Run("Ask({ display_mode = 'fullscreen' })");
    EXPECT_EQ(Str("return Told()"), "SC_PrimaryAdapter 1280,720,144; SC_SecondaryAdapter false; ");
    EXPECT_EQ(Str("return menu[table.getn(menu)]"), "fullscreen");
  }

  /**
   * With /windowed on the command line both rows show "Command line override": Apply keeps the profile's choice.
   */
  TEST_F(
    LuaScreenMode,
    TheCommandLinesModeChangesNoChoice
  )
  {
    LoadRows();
    Run(
      "profile.options = { display_mode = 'borderless', picture_resolution = '1920,1080,144', "
      "primary_adapter = '1920,1080,144' } Ask({ display_mode = 'overridden', picture_resolution = 'overridden' })"
    );
    EXPECT_EQ(Str("return Told()"), "");
    EXPECT_EQ(Str("return Keys(profile.options)"), "borderless 1920,1080,144 1920,1080,144");
    // At the start the rows apply nothing: the engine read the profile itself.
    Run("Row('display_mode').set('display_mode', 'windowed', true)");
    Run("Row('picture_resolution').set('picture_resolution', '1920,1080,144', true)");
    EXPECT_EQ(Str("return Told()"), "SC_SecondaryAdapter true; ");
  }

  TEST_F(
    LuaScreenMode,
    ARowThatIsSetByItselfGoesByTheProfile
  )
  {
    LoadRows();
    Run(
      "profile.options = { display_mode = 'borderless', picture_resolution = 'display', primary_adapter = 'borderless' "
      "}"
    );
    Run("Row('picture_resolution').set('picture_resolution', '1920,1080,144', false)");
    EXPECT_EQ(Str("return Told()"), "SC_PrimaryAdapter borderless,1920,1080,144; SC_SecondaryAdapter false; ");
  }

  TEST_F(
    LuaScreenMode,
    AltEnterComesBackToTheFullScreenItLeft
  )
  {
    Run(
      "held = { display_mode = 'borderless', picture_resolution = '1920,1080,144', primary_adapter = '1920,1080,144' }"
    );
    EXPECT_EQ(Str("return ScreenMode.Toggle(held, true, true)"), "windowed");
    EXPECT_EQ(Str("return Keys(held)"), "windowed 1920,1080,144 windowed");
    EXPECT_EQ(Str("return ScreenMode.Toggle(held, false, true)"), "borderless,1920,1080,144");
    EXPECT_EQ(Str("return Keys(held)"), "borderless 1920,1080,144 1920,1080,144");
    // A resolution chosen in the window counts.
    Run("ScreenMode.Toggle(held, true, true) held.picture_resolution = 'display'");
    EXPECT_EQ(Str("return ScreenMode.Toggle(held, false, true)"), "borderless");
    // The first time.
    Run(
      "prefs = {} held = { display_mode = 'windowed', picture_resolution = 'display', primary_adapter = 'windowed' }"
    );
    EXPECT_EQ(Str("return ScreenMode.Toggle(held, false, true)"), "fullscreen");
    EXPECT_EQ(Str("return Keys(held)"), "fullscreen display borderless");
    // The command line set the window: for this session only, and not by the profile, which wasn't asked for.
    Run(
      "held = { display_mode = 'borderless', picture_resolution = '1920,1080,144', primary_adapter = '1920,1080,144' }"
    );
    EXPECT_EQ(Str("return ScreenMode.Toggle(held, false, false)"), "fullscreen");
    EXPECT_EQ(Str("return ScreenMode.Toggle(held, true, false)"), "windowed");
    EXPECT_EQ(Str("return Keys(held)"), "borderless 1920,1080,144 1920,1080,144");
    EXPECT_TRUE(Bool("return prefs.scfa_fullscreen_text == nil"));
    // An older build hands its preference to the engine as it is: it gets no text that only this one knows.
    Run("prefs = { scfa_fullscreen_mode = '1920,1080,144' } ScreenMode.Toggle(held, true, true)");
    EXPECT_EQ(Str("return prefs.scfa_fullscreen_mode"), "1920,1080,144");
    EXPECT_EQ(Str("return prefs.scfa_fullscreen_text"), "borderless,1920,1080,144");
    Run("prefs = { scfa_fullscreen_mode = 'borderless' }");
    EXPECT_EQ(Str("return ScreenMode.Toggle(held, false, true)"), "borderless,1920,1080,144");
  }

  /**
   * FAF's CreateProfile hands primary_adapter on, and the first profile gets none.
   */
  TEST_F(
    LuaScreenMode,
    ANewProfileHasThePlayersModeAndTheFirstOneTheDefault
  )
  {
    Run(R"(
      current = nil
      local baseImport = import
      function import(path)
        return path == '/scfa/modules/lua/ui/uiscale.lua' and { SeedNewProfile = function() end } or baseImport(path)
      end
      function GetFromCurrentProfile(field) return current and current[field] end
      function SetToCurrentProfile(field, data) current[field] = data end
      function CreateProfile(name)
        current = { options = { primary_adapter = current and current.options.primary_adapter } }
        return true
      end)");
    std::ifstream in(std::string(SCFA_HOOK_LUA_DIR) + "/user/prefs.lua", std::ios::binary);
    ASSERT_TRUE(in.good());
    Run(std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()});
    EXPECT_TRUE(Bool("return CreateProfile('First')"));
    EXPECT_EQ(Str("return Keys(current.options)"), "fullscreen display borderless");
    Run(
      "current.options = { display_mode = 'borderless', picture_resolution = '1920,1080,144', "
      "primary_adapter = '1920,1080,144' } CreateProfile('Second')"
    );
    EXPECT_EQ(Str("return Keys(current.options)"), "borderless 1920,1080,144 1920,1080,144");
    Run("current.options = { primary_adapter = 'windowed' } CreateProfile('Third')");
    EXPECT_EQ(Str("return Keys(current.options)"), "windowed display windowed");
  }
} // namespace
