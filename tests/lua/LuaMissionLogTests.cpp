// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// A mission's objectives in the updated look: what the mission log's window lists
// (data/scfa/modules/lua/ui/game/missionglass.lua), the order and size of the rows in the corner of the battle
// (objectivepanel.lua), and the hooks that put both in place of FAF's (data/scfa/lua/ui/game/objectives2.lua,
// objectivedetail.lua, transmissionlog.lua).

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

  class LuaMissionLog : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run(R"(
        warned, did = {}, {}
        function LOG() end
        function WARN(text) table.insert(warned, text) end
        function LOC(text) return text and (string.gsub(text, '^<LOC [^>]*>', '')) end
        function LOCF(text, value) return string.format(LOC(text), value) end
        function IsDestroyed(control) return control.gone end
        function GetGameTime() return '00:01:00' end
        available, enabled = true, true
        modules = {
          ['/scfa/modules/lua/ui/remaster/remaster.lua'] = { Enabled = function() return enabled end },
          ['/scfa/modules/lua/ui/remaster/vector.lua'] = { Parts = {} },
          ['/scfa/modules/lua/ui/remaster/glass.lua'] = {},
          ['/scfa/modules/lua/ui/game/glasswin.lua'] = { Available = function() return available end },
          ['/scfa/modules/lua/ui/game/transmission.lua'] = {
            SpeakerLine = function(text)
              local _, _, name, words = string.find(text, '^%[(.-)%]: (.*)$')
              return name, words or text
            end },
          ['/scfa/modules/lua/ui/game/missionglass.lua'] = {
            Toggle = function(o)
              if not available then return false end
              table.insert(did, 'glass ' .. o.tab .. ' ' .. tostring(o.tag))
              return true
            end },
          ['/scfa/modules/lua/ui/game/objectivepanel.lua'] = {
            Layout = function()
              if broken then error('no drawing', 0) end
              table.insert(did, 'panel')
            end,
            Remove = function() table.insert(did, 'removed') end,
            Shown = function() table.insert(did, 'shown') end },
          ['/lua/ui/game/gamemain.lua'] = { IsNISMode = function() return cutscene end },
          ['/lua/ui/lobby/lobbyoptions.lua'] = {
            teamOptions = { { key = 'TeamSpawn', label = '<LOC a>Team Spawn', values = {
              { key = 'fixed', text = '<LOC b>Fixed', help = 'Where you stand' }, { key = 'random', text = 'Random' } } } },
            globalOpts = { { key = 'UnitCap', label = 'Unit Cap', help = 'Most units', value_text = '%s units',
              values = { '500', '1000' } } } },
        }
        function import(path) return modules[path] or {} end
        function Load(source, env)
          env = setmetatable(env or {}, { __index = _G })
          local module = assert(loadstring(source))
          setfenv(module, env)
          module()
          return env
        end
        function Did()
          local text = table.concat(did, ', ')
          did = {}
          return text
        end
      )");
      Give("windowSource", LuaFile(SCFA_GAME_UI_LUA_DIR "/missionglass.lua"));
      Give("panelSource", LuaFile(SCFA_GAME_UI_LUA_DIR "/objectivepanel.lua"));
      Give("objectivesHook", LuaFile(SCFA_HOOK_LUA_DIR "/ui/game/objectives2.lua"));
      Give("detailHook", LuaFile(SCFA_HOOK_LUA_DIR "/ui/game/objectivedetail.lua"));
      Give("logHook", LuaFile(SCFA_HOOK_LUA_DIR "/ui/game/transmissionlog.lua"));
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
    LuaMissionLog,
    TheListShowsWhatIsOpenByKindAndThenWhatIsOver
  )
  {
    Run(R"(
      local window = Load(windowSource)
      local text = {}
      for _, section in window.Sections({
        a = { type = 'primary', complete = 'incomplete', StartTime = 1 },
        b = { type = 'primary', complete = 'incomplete', StartTime = 5 },
        c = { type = 'secondary', complete = 'incomplete', StartTime = 2 },
        d = { type = 'bonus', complete = 'incomplete', StartTime = 3 },
        e = { type = 'bonus', complete = 'complete', EndTime = 9 },
        f = { type = 'primary', complete = 'failed', EndTime = 8 },
      }) do
        local tags = LOC(section.title) .. ':'
        for _, item in section.items do
          tags = tags .. ' ' .. item.tag .. (item.secret and '?' or '')
        end
        table.insert(text, tags)
      end
      text = table.concat(text, ' | ')
      assert(text == 'Primary Objectives: b a | Secondary Objectives: c | Bonus Objectives: d? | Complete: e | Failed: f', text)
      assert(table.getn(window.Sections({})) == 0)
    )");
  }

  TEST_F(
    LuaMissionLog,
    AnObjectiveSaysHowFarItIs
  )
  {
    Run(R"(
      local window = Load(windowSource)
      local function Is(data, words, share)
        data.complete = data.complete or 'incomplete'
        local said, _, part = window.StatusOf(data)
        assert(said == words, tostring(said) .. ' instead of ' .. words)
        assert(part == share or math.abs(part - share) < 0.001, words .. ' ' .. tostring(part))
      end
      Is({ progress = '(3/12)' }, '(3/12)', 0.25)
      Is({ progress = '(82%)' }, '(82%)', 0.82)
      Is({ progress = '(0/0)' }, '(0/0)', nil)
      Is({ progress = 'Hold on' }, 'Hold on', nil)
      Is({ progress = '' }, 'Incomplete', nil)
      Is({ progress = '(1/2)', hidden = true }, 'Incomplete', nil)
      Is({ targets = { Type = 'Timer', Time = 754.6 } }, '12:34', nil)
      Is({ targets = { Type = 'Timer', Time = 3725 } }, '1:02:05', nil)
      Is({ targets = { Type = 'Timer', Time = 0 } }, 'Incomplete', nil)
      Is({ progress = '(1/2)', complete = 'complete' }, 'Complete', 1)
      Is({ progress = '(1/2)', complete = 'failed' }, 'Failed', nil)
    )");
  }

  TEST_F(
    LuaMissionLog,
    TheMapPageNamesTheGameOptionsTheLobbyKnows
  )
  {
    Run(R"(
      local window = Load(windowSource)
      local text = {}
      for _, row in window.OptionRows({ TeamSpawn = 'fixed', UnitCap = 1000, Ranked = true }) do
        table.insert(text, row.label .. '=' .. row.value .. ' (' .. row.help .. ')')
      end
      text = table.concat(text, ', ')
      assert(text == 'Team Spawn=Fixed (Where you stand), Unit Cap=1000 units (Most units)', text)
      assert(table.getn(window.OptionRows({})) == 0)
    )");
  }

  TEST_F(
    LuaMissionLog,
    TheRowsInTheBattleGoFromPrimaryToBonusAndGetSmallerWhenThereAreMany
  )
  {
    Run(R"(
      local panel = Load(panelSource)
      local text = ''
      for _, entry in panel.Order({
        late = { data = { type = 'primary', StartTime = 9 } }, early = { data = { type = 'primary', StartTime = 2 } },
        side = { data = { type = 'secondary', StartTime = 1 } }, extra = { data = { type = 'bonus' } }, over = false }) do
        text = text .. entry.tag .. ' '
      end
      assert(text == 'early late side extra ', text)
      assert(panel.RowFor(3, 1080).h == 56)
      assert(panel.RowFor(9, 1080).h == 46)
      assert(panel.RowFor(9, 768).h == 38)
      assert(panel.RowFor(40, 768).h == 38, 'the smallest rows are the last resort')
    )");
  }

  TEST_F(
    LuaMissionLog,
    ThePanelFollowsEachLayoutOfTheGamesSigns
  )
  {
    Run(R"(
      function Hooked()
        return Load([[
          controls = { bg = { IsHidden = function() end }, objItems = {}, squads = {} }
          local Tooltip = { ScfaBeside = function() end, CreateMouseoverDisplay = function(_, text, _, extended, _, forced)
              table.insert(did, 'tip ' .. text.text .. ': ' .. text.body .. ' ' .. tostring(extended and forced)) end,
            DestroyMouseoverDisplay = function() table.insert(did, 'tip gone') end }
          function UpdateObjectiveItems(quiet) table.insert(did, 'signs ' .. tostring(quiet)) LayoutObjectiveItems() end
          function AddPingGroups(groups) table.insert(did, 'squads ' .. table.getsize(groups)) end
          function LayoutObjectiveItems() table.insert(did, 'faf row') end
          function LayoutSquads() end
          function SetLayout() if controls.bg then LayoutObjectiveItems() LayoutSquads() end end
          function CreateTooltip() table.insert(did, 'faf tip') end
          function DestroyTooltip() table.insert(did, 'faf tip gone') end
          function ToggleObjectives() end
        ]] .. '\n' .. objectivesHook)
      end
      function table.getsize(t) local n = 0 for _ in t do n = n + 1 end return n end
      local hud = Hooked()
      hud.UpdateObjectiveItems()
      local text = Did()
      assert(text == 'signs nil, faf row, panel', text)
      hud.CreateTooltip({}, { title = '<LOC x>Hold', description = 'The town' })
      hud.DestroyTooltip()
      text = Did()
      assert(text == 'tip Hold: The town true, faf tip gone, tip gone', text)

      -- during a cut scene FAF lays nothing out, and neither does the panel
      cutscene = true
      hud.LayoutObjectiveItems()
      assert(Did() == 'faf row')
      cutscene = false

      -- the look is switched off: the signs are made again for FAF's row, and its tooltip is back
      hud.SetLayout()
      Did()
      local destroyed = 0
      hud.controls.objItems.a = { Destroy = function() destroyed = destroyed + 1 end }
      hud.controls.objItems.b = false
      hud.controls.squads[1] = { btn = { Data = { ID = 1 } }, Destroy = function() destroyed = destroyed + 1 end }
      enabled = false
      hud.SetLayout()
      text = Did()
      assert(string.find(text, 'removed, signs true') and string.find(text, 'squads 1'), text)
      assert(not string.find(text, 'panel'), text)
      assert(destroyed == 2 and table.getsize(hud.controls.objItems) == 0)
      hud.CreateTooltip({}, {})
      assert(Did() == 'faf tip')
      enabled = true

      -- a panel that fails says so once, and FAF's row is made again as FAF makes it
      broken = true
      hud = Hooked()
      Did()
      destroyed = 0
      hud.controls.objItems.a = { Destroy = function() destroyed = destroyed + 1 end }
      hud.UpdateObjectiveItems()
      text = Did()
      assert(text == 'signs nil, faf row, faf row, removed, signs true, faf row, squads 0', text)
      assert(destroyed == 1)
      hud.UpdateObjectiveItems()
      assert(table.getn(warned) == 1, table.concat(warned, ' '))
      hud.CreateTooltip({}, {})
      text = Did()
      assert(string.find(text, 'faf tip$'), text)
    )");
  }

  TEST_F(
    LuaMissionLog,
    TheKeysOpenTheUpdatedWindowAndKeepWhatWasSaid
  )
  {
    Run(R"(
      local detail = Load([[
        GUI, isCampaign = {}, true
        function ToggleDisplay() table.insert(did, 'faf') end
        function OpenToElement(id) table.insert(did, 'faf ' .. id) end
      ]] .. '\n' .. detailHook)
      detail.ToggleDisplay()
      detail.OpenToElement('o3')
      local text = Did()
      assert(text == 'glass objectives nil, glass objectives o3', text)

      local log = Load([[
        controls = {}
        function AddEntry(entry) table.insert(did, 'faf entry') end
        function OnPostLoad() table.insert(did, 'faf loaded') end
        function ToggleTransmissionLog() table.insert(did, 'faf log') end
      ]] .. '\n' .. logHook)
      log.AddEntry({ text = { '[Fletcher]: Hold the town.' }, faction = 'UEF', soundbank = 'bank', soundcue = 'cue' })
      log.AddEntry({ text = { 'No name.' } })
      local first, last = log.ScfaEntries[2], log.ScfaEntries[1]
      assert(first.name == 'Fletcher' and first.words == 'Hold the town.' and first.cue == 'cue' and first.time == '00:01:00')
      assert(last.name == nil and last.words == 'No name.')
      log.OnPostLoad({ { text = { 'Saved.' }, name = 'INVALID NAME', color = 'ffff0000', time = '00:00:10' } })
      assert(log.ScfaEntries[1].words == 'Saved.' and log.ScfaEntries[1].faction == 'Cybran' and not log.ScfaEntries[1].name)
      assert(Did() == 'faf entry, faf entry, faf loaded')
      log.ToggleTransmissionLog()
      assert(Did() == 'glass log nil')

      -- without native drawing FAF's windows open
      available = false
      detail.ToggleDisplay()
      log.ToggleTransmissionLog()
      assert(Did() == 'faf, faf log')
    )");
  }
} // namespace
