// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// A profile follows the device's class (data/scfa/lua/options/optionslogic.lua, issue #666): a new one starts on the
// class's options, and one filled for another class takes this one's for every option the player left alone. The engine
// appends the hook to FAF's optionslogic.lua; the tests run it after stand-ins for what it takes from FAF's files.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"
#include "ScreenModeModule.h"

namespace
{
  class LuaOptionsDeviceClass : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run(R"(
        function LOG(text) logged = text end
        function import(path)
          return path == '/scfa/modules/lua/ui/screenmode.lua' and ScreenMode
            or path == '/scfa/modules/lua/ui/presetfollow.lua' and PresetFollow or {}
        end
        -- The preferences: one profile, and how often it was written to disk.
        profile = {}
        saves = 0
        function SavePreferences() saves = saves + 1 end
        local function Copy(value)
          if type(value) ~= 'table' then return value end
          local out = {}
          for k, v in value do out[k] = Copy(v) end
          return out
        end
        Prefs = {
          GetFromCurrentProfile = function(field) return profile and Copy(profile[field]) end,
          SetToCurrentProfile = function(field, data) if profile then profile[field] = Copy(data) end end,
        }
        preferences = {}
        function GetPreference(path) return path == 'profile.current' and profile and 1 or preferences[path] end
        function SetPreference(path, value) preferences[path] = value end
        -- What applies the options, the start arguments, and what one Lua state leaves the next.
        function SetCurrent(wanted) Prefs.SetToCurrentProfile('options', wanted) end
        applied = 0
        function Apply() applied = applied + 1 end
        arguments, frontEnd = {}, {}
        function HasCommandLineArg(name) return arguments[name] end
        function GetFrontEndData(key) return frontEnd[key] end
        function SetFrontEndData(key, value) frontEnd[key] = value end
        -- FAF's optionslogic.lua: the options, their items by key, and GetCurrent, which stores missing defaults.
        local options = {
          video = { items = {
            { key = 'display_mode', title = 'mode', type = 'toggle', default = 'fullscreen' },
            { key = 'picture_resolution', title = 'resolution', type = 'toggle', default = 'display' },
            { key = 'display_monitor', title = 'monitor', type = 'toggle', default = 0 },
            { key = 'graphics_api', title = 'api', type = 'toggle', default = 'd3d12' },
            { key = 'fidelity', title = 'fidelity', type = 'toggle', default = 1 },
          } },
          ui = { items = {
            { key = 'mainmenu_bgmovie', title = 'film', type = 'toggle', default = true },
            { key = 'scfa_menu_battle', title = 'battle', type = 'toggle', default = true },
          } },
        }
        optionItemMap = {}
        for _, section in options do
          for _, item in section.items do optionItemMap[item.key] = item end
        end
        function GetOptionsData() return options end
        function GetCurrent()
          local current = Prefs.GetFromCurrentProfile('options') or {}
          local missing = false
          for _, section in GetOptionsData() do
            for _, item in section.items do
              if current[item.key] == nil then
                current[item.key] = item.default
                missing = true
              end
            end
          end
          if missing then
            Prefs.SetToCurrentProfile('options', current)
            SavePreferences()
          end
          return current
        end
        function SetValue() end
        function SetCustomData(key, custom, default) optionItemMap[key].default = default end
        -- The engine (RenderFeatures.cpp): two registered entries and the options that start by the class.
        api, class, olderProfile = 'vulkan', 'low', 'medium'
        picture = ' (2880x1620)' -- what Default draws in the window as it is
        local starting = {
          render_scale = { lowest = '0', low = '0', medium = '-1', high = '-1',
            former = { medium = { '100' }, high = { '100' } } },
          fps_limit = { lowest = 'fps60', low = 'fps60', medium = 'off', high = 'off' },
          mainmenu_bgmovie = { lowest = 'false', low = 'false', medium = 'true', high = 'true' },
          scfa_menu_battle = { lowest = 'false', low = 'false', medium = 'true', high = 'true' },
          fidelity = { lowest = '0', low = '1', medium = '1', high = '1' },
        }
        for _, states in starting do states.former = states.former or {} end
        local function Feature(key, numeric, keys)
          local states = {}
          for index, text in keys do
            table.insert(states, { text = text == '-1' and 'Default' .. picture or text, key = text, value = '', level = index - 1 })
          end
          return { key = key, title = key, tip = '', console = '', after = '', numericKeys = numeric,
            restart = false, formerKey = '', default = starting[key][class], states = states }
        end
        function GetRenderFeatures()
          if api == '' then return { api = '', rayTracing = false, features = {} } end
          return {
            api = api, rayTracing = true,
            features = {
              Feature('render_scale', true, { '-1', '0', '100', '75' }),
              Feature('fps_limit', false, { 'off', 'fps60', 'fps120' }),
            },
            device = { class = class, reason = '', olderProfile = olderProfile, options = starting },
          }
        end
        -- What the profile holds, in one line.
        function Held()
          local held = GetCurrent()
          return tostring(held.render_scale) .. ' ' .. tostring(held.fps_limit) .. ' '
            .. tostring(held.mainmenu_bgmovie) .. ' ' .. tostring(held.scfa_menu_battle) .. ' '
            .. tostring(held.fidelity)
        end)");
      Run(scfa_lua_tests::ScreenModeModule());
      std::ifstream follow(std::string(SCFA_LAUNCHER_LUA_DIR) + "/../presetfollow.lua", std::ios::binary);
      ASSERT_TRUE(follow.good());
      Run(
        "PresetFollow = setmetatable({}, { __index = _G }) setfenv(1, PresetFollow)\n" +
        std::string{std::istreambuf_iterator<char>(follow), std::istreambuf_iterator<char>()}
      );
      std::ifstream in(std::string(SCFA_HOOK_LUA_DIR) + "/options/optionslogic.lua", std::ios::binary);
      ASSERT_TRUE(in.good());
      Run(std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()});
    }
  };

  TEST_F(
    LuaOptionsDeviceClass,
    ANewProfileStartsOnItsClass
  )
  {
    EXPECT_EQ(Str("return Held()"), "0 fps60 false false 1");
    EXPECT_EQ(Str("return profile.options.fps_limit"), "fps60");
    EXPECT_EQ(Str("return profile.scfa_device_class"), "low");
    // As the options' states have them: a number and a boolean, not their text.
    EXPECT_EQ(Str("return type(profile.options.render_scale)"), "number");
    EXPECT_EQ(Str("return type(profile.options.scfa_menu_battle)"), "boolean");
  }

  TEST_F(
    LuaOptionsDeviceClass,
    TheHighClassKeepsTheOptionsOwnDefaults
  )
  {
    Run("class = 'high'");
    EXPECT_EQ(Str("return Held()"), "-1 off true true 1");
    EXPECT_TRUE(Bool("return optionItemMap.mainmenu_bgmovie.default"));
  }

  /**
   * 3D resolution: a new profile starts on Default (-1), one that holds 100% keeps it.
   */
  TEST_F(
    LuaOptionsDeviceClass,
    DefaultIsForProfilesThatHoldNoRenderResolution
  )
  {
    Run("class = 'medium' olderProfile = 'medium'");
    EXPECT_EQ(Str("return Held()"), "-1 off true true 1");
    EXPECT_EQ(Str("return type(profile.options.render_scale)"), "number");
    Run("profile = { options = { render_scale = 100 }, scfa_device_class = 'medium' }");
    EXPECT_EQ(Str("return tostring(GetCurrent().render_scale)"), "100");
  }

  TEST_F(
    LuaOptionsDeviceClass,
    DefaultSaysThePictureOfTheWindowAsItIs
  )
  {
    Run("GetOptionsData()");
    EXPECT_EQ(Str("return optionItemMap.render_scale.custom.states[1].text"), "Default (2880x1620)");
    Run("picture = ' (1920x1080)' GetOptionsData()");
    EXPECT_EQ(Str("return optionItemMap.render_scale.custom.states[1].text"), "Default (1920x1080)");
  }

  /**
   * Without a profile FAF's Prefs answers with the options' defaults (FAForever/fa#7454), which it takes from the list:
   * what the hook asks for while it makes the list must not make it again.
   */
  TEST_F(
    LuaOptionsDeviceClass,
    WithoutAProfileTheOptionsAreListedOnce
  )
  {
    Run(R"(
      profile = nil
      function Prefs.GetFromCurrentProfile(field)
        local defaults = {}
        for _, section in GetOptionsData() do
          for _, item in section.items do defaults[item.key] = item.default end
        end
        return field == 'options' and defaults or nil
      end
      local features = GetRenderFeatures
      made, stored, broken = 0, 'not asked', false
      function GetRenderFeatures(options)
        made, stored = made + 1, tostring(options)
        if broken then error('no device') end
        movie = Prefs.GetFromCurrentProfile('options').mainmenu_bgmovie -- as FAF's menus do when the hook loads them
        return features()
      end
      GetOptionsData())");
    EXPECT_EQ(Num("return made"), 1.0);
    EXPECT_EQ(Str("return stored"), "nil");
    EXPECT_TRUE(Bool("return movie"));
    EXPECT_EQ(Str("return tostring(optionItemMap.fps_limit.default)"), "fps60");
    // A list that failed is made anew the next time.
    EXPECT_FALSE(Bool("broken = true return (pcall(GetOptionsData))"));
    EXPECT_TRUE(Bool("broken = false return (pcall(GetOptionsData))"));
    EXPECT_EQ(Num("return made"), 3.0);
  }

  /**
   * A phone or tablet without ray tracing hardware was in the Low class before there was a lowest one: the game's own
   * settings follow, unless the player chose them.
   */
  TEST_F(
    LuaOptionsDeviceClass,
    AWeakPhonesProfileGoesDownToTheGamesOwnLow
  )
  {
    EXPECT_EQ(Str("return Held()"), "0 fps60 false false 1");
    Run("class = 'lowest' api = 'd3d12'");
    EXPECT_EQ(Str("return Held()"), "0 fps60 false false 0");
    EXPECT_EQ(Str("return profile.scfa_device_class"), "lowest");
    Run("class = 'low' api = 'vulkan' profile = {} GetCurrent()");
    Run("profile.options.fidelity = 2 class = 'lowest' api = 'd3d12'");
    EXPECT_EQ(Str("return Held()"), "0 fps60 false false 2");
  }

  /**
   * A computer that lost its driver, or had none when it was last started, and has one now: a computer's lowest class
   * has settings of its own, which the class remembered in the profile stands for both ways.
   */
  TEST_F(
    LuaOptionsDeviceClass,
    AComputersProfileGoesDownWithoutADriverAndUpWithOne
  )
  {
    Run(R"(
      class, olderProfile = 'medium', 'medium'
      local options = GetRenderFeatures().device.options
      options.render_scale.lowest, options.fps_limit.lowest = '50', 'fps30'
      local features = GetRenderFeatures
      function GetRenderFeatures()
        local info = features()
        table.insert(info.features[1].states, { text = '50', key = '50', value = '', level = 3 })
        table.insert(info.features[2].states, { text = 'fps30', key = 'fps30', value = '', level = 3 })
        return info
      end)");
    EXPECT_EQ(Str("return Held()"), "-1 off true true 1");
    Run("class = 'lowest' api = 'd3d12'");
    EXPECT_EQ(Str("return Held()"), "50 fps30 false false 0");
    Run("profile.options.fps_limit = 'fps60' class = 'medium' api = 'vulkan'"); // chosen by the player meanwhile
    EXPECT_EQ(Str("return Held()"), "-1 fps60 true true 1");
  }

  /**
   * The engine sets the entry up itself before the options are read, with one default for every device
   * (SetupFidelitySettings).
   */
  TEST_F(
    LuaOptionsDeviceClass,
    TheEnginesOwnDefaultGivesWayToTheClasses
  )
  {
    Run("class = 'lowest' SetCustomData('fidelity', {}, 1)");
    EXPECT_EQ(Num("return optionItemMap.fidelity.default"), 0.0);
    EXPECT_EQ(Str("return Held()"), "0 fps60 false false 0");
  }

  /**
   * "Reset to defaults" reads the items' defaults.
   */
  TEST_F(
    LuaOptionsDeviceClass,
    TheGamesOwnOptionsHaveTheClassesDefaults
  )
  {
    Run("GetOptionsData()");
    EXPECT_FALSE(Bool("return optionItemMap.mainmenu_bgmovie.default"));
    EXPECT_FALSE(Bool("return optionItemMap.scfa_menu_battle.default"));
    EXPECT_EQ(Num("return optionItemMap.fidelity.default"), 1.0);
  }

  /**
   * The app's versions before the classes filled a phone's profile with what Medium has.
   */
  TEST_F(
    LuaOptionsDeviceClass,
    AnOlderPhoneProfileMovesWhereThePlayerLeftItAlone
  )
  {
    Run(
      "profile = { options = { render_scale = 75, fps_limit = 'off', mainmenu_bgmovie = true, scfa_menu_battle = true,"
      " fidelity = 2, graphics_api = 'd3d12' } }"
    );
    EXPECT_EQ(Str("return Held()"), "75 fps60 false false 2");
    EXPECT_EQ(Str("return profile.options.fps_limit"), "fps60");
    EXPECT_EQ(Str("return profile.scfa_device_class"), "low");
    // What the player turns back on stays on, and nothing is written again.
    Run("profile.options.scfa_menu_battle = true profile.options.fps_limit = 'off' saves = 0");
    EXPECT_EQ(Str("return Held()"), "75 off false true 2");
    EXPECT_EQ(Num("return saves"), 0.0);
  }

  TEST_F(
    LuaOptionsDeviceClass,
    AnOlderComputerProfileKeepsEveryOption
  )
  {
    Run(
      "olderProfile = 'low' profile = { options = { render_scale = 100, fps_limit = 'off', mainmenu_bgmovie = true,"
      " scfa_menu_battle = true, fidelity = 2, graphics_api = 'd3d12' } }"
    );
    EXPECT_EQ(Str("return Held()"), "100 off true true 2");
    EXPECT_EQ(Str("return profile.scfa_device_class"), "low");
  }

  TEST_F(
    LuaOptionsDeviceClass,
    AProfileMovesWithAChangedDevice
  )
  {
    Run("class = 'high' Held()");
    EXPECT_EQ(Str("return profile.scfa_device_class"), "high");
    // Another graphics card, with one option the player set. The options are listed anew, as at a start, for an API.
    Run("profile.options.fps_limit = 'fps120' class = 'low' api = 'd3d12'");
    EXPECT_EQ(Str("return Held()"), "0 fps120 false false 1");
    EXPECT_EQ(Str("return profile.scfa_device_class"), "low");
    EXPECT_TRUE(Bool("return string.find(logged, 'render_scale') ~= nil and string.find(logged, 'fps_limit') == nil"));
  }

  /**
   * As release 2026.12.004 leaves the profile of a player who chose nothing, on a computer of the High class: written
   * by its own optionslogic.lua here, not taken from today's table.
   */
  TEST_F(
    LuaOptionsDeviceClass,
    AnUntouchedProfileOfAnEarlierVersionMovesToo
  )
  {
    const std::string profile =
      "profile = { scfa_device_class = 'high', options = { render_scale = 100, fps_limit = 'off', "
      "mainmenu_bgmovie = true, scfa_menu_battle = true, fidelity = 1 } }";
    Run(profile + " class = 'low'");
    EXPECT_EQ(Str("return Held()"), "0 fps60 false false 1");
    EXPECT_EQ(Str("return type(profile.options.render_scale)"), "number");
    // On its own computer nothing moves: 100 % looks the same there as a player's choice of it.
    Run(profile + " class = 'high' api = 'd3d12'");
    EXPECT_EQ(Str("return Held()"), "100 off true true 1");
    // Another share was never a start: the player's.
    Run(profile + " profile.options.render_scale = 75 class = 'low' api = 'vulkan'");
    EXPECT_EQ(Str("return Held()"), "75 fps60 false false 1");
  }

  /**
   * Up to 2026.12.005 Medium had FAF's Medium shaders, half-size textures and no colour grade.
   */
  TEST_F(
    LuaOptionsDeviceClass,
    AProfileOnTheOldMediumTakesTheNewOneOnce
  )
  {
    Run(R"(
      function Look()
        local held = GetCurrent()
        return held.fidelity .. ' ' .. held.texture_level .. ' ' .. held.grade_on
      end
      function Hold(on, preset, fidelity, texture, grade)
        class = on
        api = api == 'vulkan' and 'd3d12' or 'vulkan' -- the options are listed anew, as at a start
        profile = { scfa_device_class = on, options = { render_scale = 100, fps_limit = 'off', mainmenu_bgmovie = true,
          scfa_menu_battle = true, scfa_visual_preset = preset, fidelity = fidelity, texture_level = texture,
          grade_on = grade } }
      end)");
    Run("Hold('high', 'balanced', 1, 1, 0)");
    EXPECT_EQ(Str("return Look()"), "2 0 1");
    // Chosen again afterwards, the old values are the player's.
    Run("profile.options.fidelity = 1 profile.options.texture_level = 1 profile.options.grade_on = 0 saves = 0");
    EXPECT_EQ(Str("return Look()"), "1 1 0");
    EXPECT_EQ(Num("return saves"), 0.0);
    // Another row was changed by hand: the grade that is off may be too. Rows that aren't the old Medium's stay.
    Run("Hold('medium', 'custom', 1, 1, 0)");
    EXPECT_EQ(Str("return Look()"), "2 0 0");
    Run("Hold('medium', 'custom', 0, 1, 0)");
    EXPECT_EQ(Str("return Look()"), "0 1 0");
    Run("Hold('low', 'balanced', 1, 1, 0)"); // a phone's Medium is still this one
    EXPECT_EQ(Str("return Look()"), "1 1 0");
  }

  /**
   * The preset's own Medium goes by the device for the two rows a phone draws lighter.
   */
  TEST_F(
    LuaOptionsDeviceClass,
    ThePresetsMediumIsLighterOnAPhone
  )
  {
    Run("optionItemMap.fidelity.presetKeys = { original = 0, balanced = 2, enhanced = 2, high = 2 } GetCurrent()");
    EXPECT_EQ(Num("return optionItemMap.fidelity.presetKeys.balanced"), 1.0);
    EXPECT_EQ(Num("return optionItemMap.fidelity.presetKeys.enhanced"), 2.0);
  }

  /**
   * The options are first read while the graphics card is still unknown.
   */
  TEST_F(
    LuaOptionsDeviceClass,
    NothingMovesBeforeTheGraphicsCardIsKnown
  )
  {
    Run("api = '' profile = { options = { fps_limit = 'off' } } GetCurrent()");
    EXPECT_TRUE(Bool("return profile.scfa_device_class == nil and profile.options.fps_limit == 'off'"));
    Run("api = 'vulkan' profile = nil"); // and no profile at all
    EXPECT_EQ(Str("return Held()"), "0 fps60 false false 1");
  }

  /**
   * /resetgraphics, the Android app's Reset graphics: what Defaults and Apply do on the Video tab, except for the
   * displays. The Lua state of every game applies the options again, and the player may have changed them by then.
   */
  TEST_F(
    LuaOptionsDeviceClass,
    ResetGraphicsPutsTheVideoOptionsBackOnce
  )
  {
    const std::string chosen = R"(
      local held = GetCurrent()
      held.render_scale, held.fps_limit, held.fidelity, held.scfa_menu_battle = 75, 'off', 2, true
      held.display_mode, held.primary_adapter, held.display_monitor = 'windowed', 'windowed', 2
      Prefs.SetToCurrentProfile('options', held))";
    Run(chosen);
    Run("Apply(true)");
    EXPECT_EQ(Str("return Held()"), "75 off false true 2");
    Run("arguments['/resetgraphics'] = true Apply(true)");
    EXPECT_EQ(Str("return Held()"), "0 fps60 false true 1");
    EXPECT_EQ(Str("return GetCurrent().primary_adapter"), "windowed");
    EXPECT_EQ(Num("return GetCurrent().display_monitor"), 2.0);
    Run(chosen);
    Run("Apply(true)");
    EXPECT_EQ(Str("return Held()"), "75 off false true 2");
    EXPECT_EQ(Num("return applied"), 3.0);
    // The Android app's icon's menu, while the game runs: at once, and as often as it is asked.
    Run("ScfaResetGraphics()");
    EXPECT_EQ(Str("return Held()"), "0 fps60 false true 1");
    EXPECT_EQ(Str("return GetCurrent().primary_adapter"), "windowed");
    EXPECT_EQ(Num("return applied"), 4.0);
  }

  /**
   * A profile from before Display mode and Resolution, or that another build of the game changed since: FAF's
   * GetCurrent must not fill in the two rows' defaults before primary_adapter was read.
   */
  TEST_F(
    LuaOptionsDeviceClass,
    DisplayModeAndResolutionComeFromAnOlderProfile
  )
  {
    const std::string keys = "local held = GetCurrent() return held.display_mode .. ' ' .. held.picture_resolution .. "
                             "' ' .. held.primary_adapter";
    Run("profile = { options = {} }");
    EXPECT_EQ(Str(keys), "fullscreen display borderless") << "one that says nothing";
    Run("profile = { options = { primary_adapter = 'borderless' } }");
    EXPECT_EQ(Str(keys), "borderless display borderless");
    EXPECT_EQ(Str("return profile.options.display_mode"), "borderless") << "saved";
    Run("profile.options.primary_adapter = '2560,1440,60'");
    EXPECT_EQ(Str(keys), "fullscreen 2560,1440,60 2560,1440,60");
    Run("profile.options.primary_adapter = 'windowed'");
    EXPECT_EQ(Str(keys), "windowed display windowed");
    // Applied together with the other options, they save primary_adapter for those builds.
    Run(
      "local wanted = GetCurrent() wanted.display_mode, wanted.picture_resolution = 'borderless', '1920,1080,60' "
      "SetCurrent(wanted)"
    );
    EXPECT_EQ(Str(keys), "borderless 1920,1080,60 1920,1080,60");
  }

  /**
   * FAF's AdjustFrameRate (gamemain.lua) goes through the list of the row that Resolution replaced.
   */
  TEST_F(
    LuaOptionsDeviceClass,
    TheGamesInterfaceStillFindsTheListOfRates
  )
  {
    Run(
      "SetCustomData('picture_resolution', { states = { { key = 'display' }, { key = '1920,1080,144' } } }, 'display')"
    );
    EXPECT_EQ(Str("return preferences.options_overrides.primary_adapter.custom.states[2].key"), "1920,1080,144");
    EXPECT_EQ(Str("return preferences.options_overrides.primary_adapter.default"), "borderless");
    Run("SetCustomData('picture_resolution', { states = { { key = 'overridden' } } }, 'overridden')");
    EXPECT_EQ(Str("return preferences.options_overrides.primary_adapter.default"), "overridden");
  }

  /**
   * The menus can be in a window while the profile holds a full-screen mode (windowedmenu.lua). Alt+Enter
   * and system fullscreen toggles go to that mode.
   */
  TEST_F(
    LuaOptionsDeviceClass,
    FullScreenFromAWindowedMenuTakesTheProfilesMode
  )
  {
    Run(R"(
      executed = {}
      function ConExecute(command) table.insert(executed, command) end
      local prefs = { scfa_fullscreen_mode = 'borderless' }
      function GetPreference(key) return prefs[key] end
      function SetPreference(key, value) prefs[key] = value end
      local baseImport = import
      function import(path)
        if string.find(path, 'windowedmenu') then return { OnPrimaryAdapterChanged = function() end } end
        return baseImport(path)
      end
      profile = { options = { primary_adapter = '2560,1440,60' } }
      ScfaToggleFullscreen(false, true))");
    EXPECT_EQ(Str("return executed[1]"), "SC_PrimaryAdapter 2560,1440,60");
    EXPECT_EQ(Str("return profile.options.primary_adapter"), "2560,1440,60");
    Run("profile.options.primary_adapter = 'windowed' executed = {} ScfaToggleFullscreen(false, true)");
    EXPECT_EQ(Str("return executed[1]"), "SC_PrimaryAdapter borderless");
    // The command line set the window (/windowed): the profile's mode was not asked for, and stays as it is.
    Run("profile.options.primary_adapter = '1024,768,0' executed = {} ScfaToggleFullscreen(false, false)");
    EXPECT_EQ(Str("return executed[1]"), "SC_PrimaryAdapter borderless");
    EXPECT_EQ(Str("return profile.options.primary_adapter"), "1024,768,0");
    // Tiling switches the same option to Windowed. Going fullscreen again restores the previous resolution.
    Run("executed = {} ScfaToggleFullscreen(true, true)");
    EXPECT_EQ(Str("return executed[1]"), "SC_PrimaryAdapter windowed");
    EXPECT_EQ(Str("return profile.options.primary_adapter"), "windowed");
    Run("executed = {} ScfaToggleFullscreen(false, true)");
    EXPECT_EQ(Str("return executed[1]"), "SC_PrimaryAdapter 1024,768,0");
    EXPECT_EQ(Str("return profile.options.primary_adapter"), "1024,768,0");
  }
  /**
   * Ray traced, chosen on a card that traces rays, shows and runs as High on one that doesn't, and is still the
   * player's choice when that card is back.
   */
  TEST_F(
    LuaOptionsDeviceClass,
    AStateTheDeviceLacksWaitsForTheDeviceThatHasIt
  )
  {
    Run(R"(
      class = 'high'
      rays = true
      local features = GetRenderFeatures
      function GetRenderFeatures(options)
        local out = features(options)
        local states = {}
        for index, key in { '0', '1', '2', 'rays' } do
          if key ~= 'rays' or rays then
            table.insert(states, { text = key, key = key, value = '', level = index - 1 })
          end
        end
        table.insert(out.features, { key = 'ambient_occlusion', title = 'ao', tip = '', console = '', after = '',
          numericKeys = false, restart = false, formerKey = '', default = '0', states = states,
          standIns = rays and {} or { rays = '2' } })
        return out
      end
      function Kept() return tostring(profile.options.ambient_occlusion) end
      GetOptionsData()
      local options = GetCurrent()
      options.ambient_occlusion = 'rays'
      SetCurrent(options))");
    EXPECT_EQ(Str("return Kept()"), "rays");
    // Another card, in another session: the list is made for it.
    Run("rays = false api = 'd3d11' GetOptionsData()");
    EXPECT_EQ(Str("return tostring(GetCurrent().ambient_occlusion)"), "2");
    Run("local options = GetCurrent() options.fps_limit = 'fps120' SetCurrent(options)");
    EXPECT_EQ(Str("return Kept() .. ' ' .. profile.options.fps_limit"), "rays fps120");
    Run("rays = true api = 'vulkan' GetOptionsData()");
    EXPECT_EQ(Str("return tostring(GetCurrent().ambient_occlusion)"), "rays");
    // What the player picks on the other card instead is the new choice.
    Run(
      "rays = false api = 'd3d11' GetOptionsData() "
      "local options = GetCurrent() options.ambient_occlusion = '1' SetCurrent(options)"
    );
    EXPECT_EQ(Str("return Kept()"), "1");
  }

  /**
   * A new release on a saved profile: the rows of the Graphics presets, as the engine lists them, on a computer.
   */
  class LuaOptionsNewRelease : public LuaOptionsDeviceClass
  {
  protected:
    void SetUp() override
    {
      LuaOptionsDeviceClass::SetUp();
      Run(R"(
        class = 'high'
        -- key = original, balanced, enhanced, high
        rows = {
          ambient_occlusion = { '0', '0', '-1', 'rays' }, shadow_cascades = { '0', '0', '3', '3' },
          sharpen_level = { '0', '1', '2', '2' }, texture_anisotropy = { '0', '1', '2', '3' },
          water_detail = { '0', '0', '1', '1' }, water_caustics = { '0', '0', '2', '3' },
          grass_tufts = { '0', '0', '0', '1' }, grade_on = { '0', '1', '1', '2' },
        }
        scale = '-1' -- what 3D resolution starts on
        local features = GetRenderFeatures
        local function States(keys)
          local states, listed = {}, {}
          for index, key in keys do
            if not listed[key] then
              listed[key] = true
              table.insert(states, { text = key, key = key, value = '', level = index - 1 })
            end
          end
          return states
        end
        function GetRenderFeatures(options)
          local out = features(options)
          out.startingPreset = 'balanced'
          out.device.options.fidelity = { lowest = '0', low = '1', medium = '2', high = '2', former = {} }
          out.device.options.texture_level = { lowest = '2', low = '1', medium = '0', high = '0', former = {} }
          for _, feature in out.features do
            if feature.key == 'render_scale' then feature.default = scale end
          end
          table.insert(out.features, { key = 'scfa_visual_preset', title = 'preset', tip = '', console = '',
            after = '', numericKeys = false, restart = false, formerKey = '', visualPreset = true,
            default = options and next(options) and 'custom' or 'balanced',
            states = States({ 'original', 'balanced', 'enhanced', 'high', 'custom' }) })
          for key, keys in rows do
            table.insert(out.features, { key = key, title = key, tip = '', console = '', after = '',
              numericKeys = false, restart = false, formerKey = '', default = keys[2], states = States(keys),
              presets = { original = keys[1], balanced = keys[2], enhanced = keys[3], high = keys[4] } })
          end
          return out
        end
        optionItemMap.fidelity.presetKeys = { original = 0, balanced = 2, enhanced = 2, high = 2 }
        optionItemMap.texture_level = { key = 'texture_level', title = 'textures', type = 'toggle', default = 1 }
        table.insert(GetOptionsData().video.items, optionItemMap.texture_level)
        optionItemMap.texture_level.presetKeys = { original = 2, balanced = 0, enhanced = 0, high = 0 }
        -- As an untouched profile of release 2026.11.016 is written: no Graphics preset.
        function OldProfile()
          profile = { options = { ambient_occlusion = -1, shadow_cascades = 3, sharpen_level = 2,
            texture_anisotropy = 2, water_detail = 1, water_caustics = 2, grade_on = 1, fidelity = 1, texture_level = 1,
            render_scale = 100 } }
        end
        -- The next start of the game: the options are listed anew.
        function Start()
          api = api == 'vulkan' and 'd3d12' or 'vulkan'
          return GetCurrent()
        end
        function Rows()
          local held = Start()
          local text = held.scfa_visual_preset
          for _, key in { 'ambient_occlusion', 'shadow_cascades', 'sharpen_level', 'texture_anisotropy', 'water_detail',
            'water_caustics', 'grass_tufts', 'grade_on', 'fidelity', 'texture_level' } do
            text = text .. ' ' .. tostring(held[key])
          end
          return text
        end)");
    }
  };

  TEST_F(
    LuaOptionsNewRelease,
    AnUntouchedProfileFromBeforeThePresetsGetsWhatANewOneDoes
  )
  {
    Run("profile = {}");
    const std::string fresh = Str("return Rows()");
    EXPECT_EQ(fresh, "balanced 0 0 1 1 0 0 0 1 2 0");
    Run("OldProfile()");
    EXPECT_EQ(Str("return Rows()"), fresh);
    EXPECT_EQ(Str("return profile.options.scfa_visual_preset"), "balanced") << "saved";
    // A release in between had named it Custom already, and given it that release's Medium.
    Run(
      "OldProfile() profile.scfa_medium_look = 1 local held = profile.options held.scfa_visual_preset = 'custom' "
      "held.grass_tufts = 0 held.fidelity = 2 held.texture_level = 0 held.water_caustics = 0"
    );
    EXPECT_EQ(Str("return Rows()"), fresh);
  }

  TEST_F(
    LuaOptionsNewRelease,
    AProfileWithAChoiceOfItsOwnStaysCustom
  )
  {
    Run("OldProfile() profile.options.shadow_cascades = 0");
    EXPECT_EQ(Str("return Rows()"), "custom -1 0 2 2 1 2 0 1 2 0");
    EXPECT_EQ(Str("return Rows()"), "custom -1 0 2 2 1 2 0 1 2 0") << "and at the next start";
    Run("OldProfile() profile.options.scfa_visual_preset = 'custom' profile.options.grass_tufts = 1");
    EXPECT_EQ(Str("return Rows()"), "custom -1 3 2 2 1 2 1 1 2 0");
    // The same values, chosen as the preset High.
    Run("OldProfile() profile.options.scfa_visual_preset = 'enhanced'");
    EXPECT_EQ(Str("return Rows()"), "enhanced -1 3 2 2 1 2 0 1 2 0");
    // Custom that was chosen later than this release stays too, with any values.
    Run("profile.options.scfa_visual_preset = 'custom'");
    EXPECT_EQ(Str("return Rows()"), "custom -1 3 2 2 1 2 0 1 2 0");
  }

  /**
   * A release changes what Medium and Ultra give, and adds a row that is on in Ultra only.
   */
  TEST_F(
    LuaOptionsNewRelease,
    AProfileOnAPresetFollowsThePreset
  )
  {
    Run("profile = {} Start()");
    Run("rows.water_caustics = { '0', '1', '2', '3' } rows.sharpen_level = { '0', '2', '2', '3' }");
    EXPECT_EQ(Str("return Rows()"), "balanced 0 0 2 1 0 1 0 1 2 0");

    Run(
      "local held = GetCurrent() for key, keys in rows do held[key] = keys[4] end "
      "held.scfa_visual_preset = 'high' SetCurrent(held)"
    );
    Run("rows.sun_disc = { '0', '0', '0', '1' } rows.texture_anisotropy = { '0', '1', '2', '4' }");
    EXPECT_EQ(Str("return Rows() .. ' ' .. tostring(GetCurrent().sun_disc)"), "high rays 3 3 4 1 3 1 2 2 0 1");

    // On Custom the rows are the player's, whatever the presets become.
    Run("local held = GetCurrent() held.sun_disc = 0 held.scfa_visual_preset = 'custom' SetCurrent(held) GetCurrent()");
    Run("rows.sun_disc = { '1', '1', '1', '2' } rows.water_caustics = { '0', '2', '2', '4' }");
    EXPECT_EQ(Str("return Rows() .. ' ' .. tostring(GetCurrent().sun_disc)"), "custom rays 3 3 4 1 3 1 2 2 0 0");
  }

  /**
   * Nothing is written at a start that changes nothing.
   */
  TEST_F(
    LuaOptionsNewRelease,
    ADefaultMovesOnlyWhereThePlayerLeftIt
  )
  {
    Run("profile = {} Start() scale = '75'");
    EXPECT_EQ(Str("return tostring(Start().render_scale)"), "75");
    Run("local held = GetCurrent() held.render_scale = 100 SetCurrent(held) scale = '-1'");
    EXPECT_EQ(Str("return tostring(Start().render_scale)"), "100");
    Run("Start() saves = 0 Start() GetCurrent()");
    EXPECT_EQ(Num("return saves"), 0.0);
    // 100 % from before this release could be the player's: it stays.
    Run("OldProfile() Start()");
    EXPECT_EQ(Str("return tostring(Start().render_scale)"), "100");
  }

  TEST_F(
    LuaOptionsNewRelease,
    ADamagedRecordCountsAsNone
  )
  {
    for (const char* const record : {"'text'", "7", "{}", "{ given = 'text' }", "{ given = { grade_on = 3 } }"}) {
      Run(std::string("profile = {} Start() profile.scfa_option_starts = ") + record);
      EXPECT_EQ(Str("return Rows()"), "balanced 0 0 1 1 0 0 0 1 2 0") << record;
      EXPECT_EQ(Str("return type(profile.scfa_option_starts.given.grade_on)"), "table") << record;
    }
  }

  /**
   * Low got FAF's rows later than its profiles, and 2026.12.006 gave them Medium's shaders and textures.
   */
  TEST_F(
    LuaOptionsNewRelease,
    LowKeepsItsLightShadersAndTextures
  )
  {
    const std::string low = "profile = { scfa_device_class = 'high', options = { scfa_visual_preset = 'original', "
                            "ambient_occlusion = 0, shadow_cascades = 0, sharpen_level = 0, texture_anisotropy = 0, "
                            "water_detail = 0, water_caustics = 0, grade_on = 0, fidelity = 1, texture_level = 1 } }";
    Run(low);
    EXPECT_EQ(Str("return Rows()"), "original 0 0 0 0 0 0 0 0 0 2");
    Run(low + " profile.scfa_medium_look = 1 profile.options.fidelity = 2 profile.options.texture_level = 0");
    EXPECT_EQ(Str("return Rows()"), "original 0 0 0 0 0 0 0 0 0 2");
  }
} // namespace
