// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Hotbuild sets (data/scfa/modules/lua/ui/game/hotbuildsets.lua): what a press of a set's key builds, how a row is
// filled for the other factions, and how a set's key is kept in the profile.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  [[nodiscard]] std::string LuaFile(
    const std::string& name
  )
  {
    std::ifstream in(name, std::ios::binary);
    EXPECT_TRUE(in.good()) << name;
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  }

  class LuaHotbuildSets : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run(R"(
        profile, keymap, did = {}, {}, {}
        function LOC(text) return (string.gsub(text, '^<LOC [^>]*>', '')) end
        function SavePreferences() table.insert(did, 'saved') end
        function SessionIsActive() return playing == true end
        function SessionIsReplay() return replay == true end
        function ConExecute(text) table.insert(did, text) end
        function table.deepcopy(t)
          if type(t) ~= 'table' then return t end
          local copy = {}
          for k, v in t do copy[k] = table.deepcopy(v) end
          return copy
        end
        function table.find(t, value) for k, v in t do if v == value then return k end end end
        names = {}
        modules = {
          ['/lua/user/prefs.lua'] = { GetFromCurrentProfile = function(key) return profile[key] end,
            SetToCurrentProfile = function(key, value) profile[key] = value end },
          ['/lua/keymap/keydescriptions.lua'] = { keyDescriptions = names },
          ['/lua/keymap/keymapper.lua'] = {
            GetCurrentKeyMap = function() return keymap end,
            GetKeyMappingDetails = function()
              local all = {}
              for key, action in keymap do all[key] = { id = action, name = names[action] or action } end
              return all
            end,
            GetKeyActions = function() return { select = { action = 'UI_Select' } } end,
            SetUserKeyMapping = function(key, old, action) if old then keymap[old] = nil end keymap[key] = action end,
            GetKeyMappings = function() return 'keys' end, GenerateHotbuildModifiers = function() return 'modifiers' end,
            ClearUserKeyMapping = function(key) if key then keymap[key] = nil end end },
          ['/scfa/modules/lua/ui/game/replay_timeline.lua'] = { AddKey = function() table.insert(did, 'bar key') end },
          ['/lua/keymap/hotkeylabels.lua'] = { init = function() table.insert(did, 'labels') end },
          ['/lua/keymap/hotbuild.lua'] = { getUnitKeyGroups = function() return groups or {} end,
            ScfaPress = function(set) table.insert(did, 'press ' .. set.name) end },
          ['/lua/factions.lua'] = { Factions = { { Key = 'uef', GAZ_UI_Info = { BuildingIdPrefixes = { 'ueb' } } },
            { Key = 'cybran', GAZ_UI_Info = { BuildingIdPrefixes = { 'urb', 'xrb' } } } } },
        }
        function import(path) return modules[path] end
        function Unit(row, faction) return { row = row, GetBlueprint = function()
          return { General = { FactionName = faction } } end } end
      )");
      Give("source", LuaFile(SCFA_GAME_UI_LUA_DIR "/hotbuildsets.lua"));
      Run(R"(
        Sets = setmetatable({}, { __index = _G })
        local module = assert(loadstring(source))
        setfenv(module, Sets)
        module()
      )");
    }

    void Give(
      const char* const name,
      const std::string& text
    )
    {
      lua_pushlstring(L(), text.data(), text.size());
      lua_setglobal(L(), name);
    }
  };

  TEST_F(
    LuaHotbuildSets,
    EachPressIsARowTheEngineersCanBuild
  )
  {
    Run(R"(
      local template = { 4, 4, { 'ueb1301', 0, 0, 0 }, { 'ueb4202', 0, 4, 0 } }
      local set = { rows = { e1 = { uef = 'ueb1202', cybran = 'urb1202' }, e2 = { cybran = 'urb1301' },
        e3 = { uef = 'ueb1303' }, e4 = { uef = { name = 'T', data = template }, cybran = { name = 'T', data = template } } } }
      local presses = Sets.Presses(set, 'uef', { 'ueb1202', 'ueb1301', 'ueb4202' })
      -- the second row has nothing of the faction, the third can't be built
      assert(table.getn(presses) == 2)
      assert(presses[1].unit == 'ueb1202' and presses[1].data == nil)
      assert(presses[2].unit == 'ueb1301' and presses[2].data[4][1] == 'ueb4202')
      -- another faction builds its own buildings from the same template, which stays as it was
      presses = Sets.Presses(set, 'cybran', { 'urb1202', 'urb1301', 'urb4202' })
      assert(table.getn(presses) == 3 and presses[3].data[3][1] == 'urb1301' and presses[3].data[4][1] == 'urb4202')
      assert(template[3][1] == 'ueb1301')
      -- a template with a building nobody can build is no press
      assert(table.getn(Sets.Presses(set, 'cybran', { 'urb1301' })) == 1)
    )");
  }

  TEST_F(
    LuaHotbuildSets,
    AFactoryBuildsTheRowOfItsLayerAndTech
  )
  {
    Run(R"(
      Sets.RowOf = function(unit) return unit.row end
      local set = { rows = { Land3 = { uef = 'uel0303' }, Air2 = { uef = { name = 'Q',
        data = { { id = 'uea0303', count = 2 }, { id = 'uea0304' } } } }, Land1 = { uef = 'uel0201', cybran = 'url0107' } } }
      local all = { 'uel0303', 'uel0201', 'url0107', 'uea0303', 'uea0304' }
      local function Text(selection, count, buildable)
        local text = {}
        for _, order in Sets.Orders(set, selection, count, function() return buildable or all end) do
          for _, item in order.items do
            table.insert(text, table.getn(order.units) .. 'x ' .. item.id .. ' ' .. item.count)
          end
        end
        return table.concat(text, ', ')
      end
      local land, air = Unit('Land3', 'UEF'), Unit('Air2', 'UEF')
      assert(Text({ land, air, land }, 5) == '2x uel0303 5, 1x uea0303 10, 1x uea0304 5', Text({ land, air, land }, 5))
      assert(Text({ Unit('Land1', 'UEF'), Unit('Land1', 'Cybran') }, 1) == '1x uel0201 1, 1x url0107 1')
      assert(Text({ Unit('Naval1', 'UEF') }, 1) == '')
      -- a queue with a unit that can't be built is not built in part
      assert(Text({ air }, 1, { 'uea0303' }) == '')
      -- a unit that builds others takes the first row it can build
      assert(Text({ Unit(nil, 'UEF') }, 1, { 'uel0201' }) == '1x uel0201 1')
    )");
  }

  TEST_F(
    LuaHotbuildSets,
    TheOtherFactionsGetTheUnitWithTheSameRole
  )
  {
    Run(R"(
      __blueprints = {
        uel0201 = { Categories = { 'TECH1', 'LAND', 'TANK', 'DIRECTFIRE', 'UEF' } },
        url0106 = { Categories = { 'TECH1', 'LAND', 'BOT', 'DIRECTFIRE', 'CYBRAN' } },
        url0107 = { Categories = { 'TECH1', 'LAND', 'BOT', 'DIRECTFIRE', 'CYBRAN', 'REPAIR' } },
        url0205 = { Categories = { 'TECH2', 'LAND', 'TANK', 'DIRECTFIRE' } },
      }
      groups = { Tank = { 'uel0201', 'url0107' }, Bots = { 'url0106' } }
      assert(Sets.Role('uel0201', { 'url0106', 'url0107', 'url0205' }) == 'url0107')
      assert(Sets.Role('uel0201', { 'url0205' }) == nil)
      Sets.Choices = function(row, faction) return faction == 'cybran' and { 'url0106', 'url0107' } or {} end
      local set = { rows = { Land1 = { uef = 'uel0201' } } }
      Sets.Fill(set, 'Land1')
      assert(set.rows.Land1.cybran == 'url0107' and set.rows.Land1.aeon == nil)
      -- a filled cell stays, and an empty row fills nothing
      set.rows.Land1.cybran = 'url0106'
      Sets.Fill(set, 'Land1')
      Sets.Fill(set, 'Land2')
      assert(set.rows.Land1.cybran == 'url0106' and set.rows.Land2 == nil)
    )");
  }

  TEST_F(
    LuaHotbuildSets,
    ASetsKeyIsAnActionOfTheProfile
  )
  {
    Run(R"(
      keymap = { M = 'move', P = 'patrol' }
      local first = Sets.New({})
      assert(first.id == 1)
      first.name, first.action, first.rows.e1 = 'Mass', 'select', { uef = 'ueb1202' }
      local second = Sets.New({ first })
      assert(second.id == 2)
      assert(Sets.TakenBy('M', first) == 'move' and Sets.TakenBy('X', first) == nil)
      Sets.Save({ first, second }, { [1] = 'M' })
      assert(keymap.M == 'scfa_hotbuild_1' and keymap.P == 'patrol')
      assert(names.scfa_hotbuild_1 == 'Hotbuild set: Mass')
      assert(Sets.KeyOf(first) == 'M' and Sets.KeyOf(second) == nil and Sets.TakenBy('M', first) == nil)
      assert(string.find(profile.UserKeyActions.scfa_hotbuild_1.action, 'Press(1)', 1, true))
      -- the saved sets are the profile's own copy
      first.name = 'Changed'
      assert(Sets.Sets()[1].name == 'Mass')
      did = {}
      Sets.Press(1)
      Sets.Press(7)
      assert(table.concat(did, ', ') == 'UI_Select, press Mass', table.concat(did, ', '))
      -- another key, then no set at all
      first.name = 'Mass'
      Sets.Save({ first, second }, { [1] = 'N', [2] = 'P' })
      assert(keymap.M == nil and keymap.N == 'scfa_hotbuild_1' and keymap.P == 'scfa_hotbuild_2')
      Sets.Save({ second }, { [2] = 'P' })
      assert(keymap.N == nil and profile.UserKeyActions.scfa_hotbuild_1 == nil and names.scfa_hotbuild_1 == nil)
      assert(table.getn(Sets.Sets()) == 1 and keymap.P == 'scfa_hotbuild_2')
    )");
  }

  TEST_F(
    LuaHotbuildSets,
    ASetKeepsItsKeyWhenAnotherPresetComes
  )
  {
    Run(R"(
      local set = Sets.New({})
      set.name = 'Mass'
      Sets.Save({ set }, { [1] = 'M' })
      -- a preset replaced every binding, as the Key Bindings page does it
      for key in keymap do keymap[key] = nil end
      keymap.P = 'patrol'
      Sets.KeysChanged(true)
      assert(keymap.M == 'scfa_hotbuild_1' and keymap.P == 'patrol')
      -- another key given on that page is the one kept from then on, also when none is left
      keymap.M, keymap.N = nil, 'scfa_hotbuild_1'
      Sets.KeysChanged()
      keymap.N = nil
      Sets.KeysChanged(true)
      assert(keymap.N == 'scfa_hotbuild_1' and keymap.M == nil)
      keymap.N = nil
      Sets.KeysChanged()
      Sets.KeysChanged(true)
      assert(keymap.N == nil and keymap.M == nil)
    )");
  }

  TEST_F(
    LuaHotbuildSets,
    TheGameGetsItsModifiersAndTheReplayBarsKeyBackAndItsButtonsTheirLabels
  )
  {
    Run(R"(
      function IN_ClearKeyMap() table.insert(did, 'clear') end
      function IN_AddKeyMapTable(keys) table.insert(did, keys) end
      Sets.ApplyKeys()
      assert(table.concat(did, ', ') == 'clear, keys, modifiers', table.concat(did, ', '))
      did, playing = {}, true
      Sets.ApplyKeys()
      assert(table.concat(did, ', ') == 'clear, keys, modifiers, labels', table.concat(did, ', '))
      did, replay = {}, true
      Sets.ApplyKeys()
      assert(table.concat(did, ', ') == 'clear, keys, modifiers, bar key, labels', table.concat(did, ', '))
    )");
  }
} // namespace
