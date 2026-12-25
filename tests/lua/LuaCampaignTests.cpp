// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The launcher's Campaign page without a launcher: what its list holds (campaigns.lua), with FAF's missions and without
// them, and an operation's briefing (briefing.lua): when each line is said and the side it starts with.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaCampaign : public scfa_lua_tests::LuaFixture
  {
  protected:
    static std::string Source(
      const char* name
    )
    {
      std::ifstream in(std::string(SCFA_LAUNCHER_LUA_DIR) + "/" + name, std::ios::binary);
      EXPECT_TRUE(in.good()) << name;
      return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    }

    void SetUp() override
    {
      // The six operations with the profile's results: the first won at Normal and Hard as Aeon, the second open to it.
      LoadLauncherLang();
      Run(R"(
        function LOG() end
        function WARN() end
        function LOC(text) return text and (string.gsub(text, '^<LOC [^>]+>', '')) end
        saved = { aeon = { X1CA_001 = { {}, { allPrimary = true }, { allPrimary = true } } } }
        local names = { 'Black Day', 'Dawn', 'Red Flag', 'Meltdown', 'Mind Games', 'Overlord' }
        local Manager = {
          GetCampaignSequence = function()
            local keys = {}
            for i = 1, 6 do keys[i] = 'X1CA_00' .. i end
            return keys
          end,
          IsOperationSelectable = function(faction, key) return faction == 'aeon' and key == 'X1CA_002' end,
        }
        function import(path)
          if path == '/scfa/modules/lua/ui/launcher/lang.lua' then return launcherLang end
          if path == '/scfa/modules/lua/ui/launcher/campaigns.lua' then return { kFactions = { 'uef', 'aeon', 'cybran' } } end
          if path == '/lua/ui/campaign/campaignmanager.lua' then return Manager end
          if path == '/lua/user/prefs.lua' then
            return { GetFromCurrentProfile = function() return saved end }
          end
          local _, _, key, number = string.find(path, '^/maps/(X1CA_00(%d))/')
          if key then
            return { opDesc = '<LOC d>Story ' .. number, operationData = {
              long_name = '<LOC n>Operation: ' .. names[tonumber(number)], opMap = '/maps/' .. key .. '/s.lua' } }
          end
          return {}
        end)");
      Run(Source("campaigns.lua"));
      Run(R"(
        function Names(rows)
          local out = {}
          for _, row in rows do
            table.insert(out, row.kind == 'group' and (row.group.name .. ' ' .. row.won .. '/' .. row.count ..
              (row.open and ' open' or '')) or row.name)
          end
          return table.concat(out, ', ')
        end
        -- FAF's missions as coop.lua reads them; the second campaign's map is not an operation's.
        function Missions()
          return {
            { key = '1', id = '1', name = 'Black Day', campaign = 'Forged Alliance campaign', folder = 'x1ca_coop_001.v0030' },
            { key = '2', id = '2', name = 'Dawn', campaign = 'Forged Alliance campaign', folder = 'x1ca_coop_002.v0020' },
            { key = '9', id = '9', name = 'Joust', campaign = 'UEF Campaign', folder = 'scca_coop_e01.v0021' },
          }
        end)");
    }
  };

  TEST_F(
    LuaCampaign,
    AFafMissionTakesTheOperationOfItsMapWhateverTheVersion
  )
  {
    EXPECT_EQ(Str("return MapKey('x1ca_coop_001.v0030')"), "x1ca_001");
    EXPECT_EQ(Str("return MapKey('X1CA_001')"), "x1ca_001");
    EXPECT_EQ(Str("return MapKey(nil)"), "");
  }

  TEST_F(
    LuaCampaign,
    AnOperationKnowsItsHardestWinAndWhoCanPlayIt
  )
  {
    Run("list = Operations()");
    EXPECT_EQ(Num("return table.getn(list)"), 6.0);
    EXPECT_EQ(Str("return list[1].name .. ', ' .. list[1].story"), "Black Day, Story 1");
    EXPECT_EQ(Num("return list[1].won"), 3.0);
    EXPECT_TRUE(Bool("return list[2].won == nil"));
    // The first is open to every side, a later one only to the side that won the one before.
    EXPECT_TRUE(Bool("return list[1].open.uef and list[2].open.aeon and not list[2].open.uef"));
  }

  TEST_F(
    LuaCampaign,
    WithoutFafTheListIsTheGamesOwnCampaign
  )
  {
    Run("groups = Groups(nil, Operations(), {})");
    EXPECT_EQ(
      Str("return Names(Rows(groups, { ['Forged Alliance campaign'] = true }, ''))"),
      "Forged Alliance campaign 1/6 open, Black Day, Dawn, Red Flag, Meltdown, Mind Games, Overlord"
    );
    // The second is open to the side that won the first, the third to nobody yet.
    EXPECT_TRUE(
      Bool("return not groups[1].items[1].locked and not groups[1].items[2].locked and groups[1].items[3].locked")
    );
    // Such a mission has no map of FAF's to host, and its briefing's operation.
    EXPECT_EQ(Str("return groups[1].items[2].folder .. groups[1].items[2].operation.key"), "X1CA_002");
  }

  TEST_F(
    LuaCampaign,
    FafsMissionsTakeTheOperationsPlacesAndTheMissingOnesJoinThem
  )
  {
    Run("groups = Groups(Missions(), Operations(), Films(Operations()))");
    EXPECT_EQ(
      Str("return Names(Rows(groups, { ['Forged Alliance campaign'] = true }, ''))"),
      "Forged Alliance campaign 1/6 open, Black Day, Dawn, Red Flag, Meltdown, Mind Games, Overlord, UEF Campaign 0/1, "
      "Saves, films and tutorial 0/9"
    );
    EXPECT_EQ(Str("return groups[1].items[1].id .. groups[1].items[1].operation.key"), "1X1CA_001");
    EXPECT_TRUE(Bool("return groups[2].items[1].operation == nil"));
  }

  TEST_F(
    LuaCampaign,
    ASearchOpensWhatItFindsAndHidesTheRest
  )
  {
    Run("groups = Groups(Missions(), Operations(), {})");
    EXPECT_EQ(Str("return Names(Rows(groups, {}, 'joust'))"), "UEF Campaign 0/1 open, Joust");
    EXPECT_EQ(Str("return Names(Rows(groups, {}, 'nothing like it'))"), "");
    // A result on FAF counts as won too.
    EXPECT_EQ(Str("return Names(Rows(groups, {}, 'joust', { ['9'] = {} }))"), "UEF Campaign 1/1 open, Joust");
  }

  TEST_F(
    LuaCampaign,
    TheLastFilmsOpenOnceTheCampaignIsWonAndTheCreditsForTheSideThatWonIt
  )
  {
    Run(R"(
      function Locked()
        local out = {}
        for _, film in Films(Operations()) do
          if film.locked then table.insert(out, film.key) end
        end
        return table.concat(out, ' ')
      end)");
    EXPECT_EQ(Str("return Locked()"), "outro credits_uef credits_aeon credits_cybran postoutro");
    Run("saved.aeon.X1CA_006 = { { allPrimary = true } }");
    EXPECT_EQ(Str("return Locked()"), "credits_uef credits_cybran");
  }

  TEST_F(
    LuaCampaign,
    ThePlayersBestTimesAreKeptAloneAndWithOthers
  )
  {
    Run(
      "best = Best({ { mission = '1', seconds = 900, count = 1 }, { mission = '1', seconds = 700, count = 1 }, "
      "{ mission = '1', seconds = 500, count = 3 }, { mission = '2', seconds = 60, count = 2 } })"
    );
    EXPECT_EQ(Str("return best['1'].alone .. ' ' .. best['1'].others"), "700 500");
    EXPECT_TRUE(Bool("return best['2'].alone == nil and best['2'].others == 60"));
  }

  TEST_F(
    LuaCampaign,
    TheBriefingsLinesFollowTheirLengthAndItsSideTheLastPlayed
  )
  {
    Run(Source("briefing.lua"));
    // "HQ: " and 6 letters: 10 x 0.06 s, then the next line.
    EXPECT_EQ(
      Str(
        "local cues = Cues({ { character = 'HQ', text = '<LOC a>Attack' }, { character = 'HQ', text = 'Go' } }) "
        "return string.format('%.2f %.2f', cues[1], cues[2])"
      ),
      "0.00 0.60"
    );
    EXPECT_EQ(Str("return Clock(108.7) .. ' ' .. Clock(0) .. ' ' .. Clock(nil)"), "1:48 0:00 0:00");
    EXPECT_EQ(Str("return StartingFaction({ aeon = true, cybran = true }, 'cybran')"), "cybran");
    EXPECT_EQ(Str("return StartingFaction({ aeon = true, cybran = true }, 'uef')"), "aeon");
    EXPECT_EQ(Str("return StartingFaction({}, nil)"), "uef");
  }
} // namespace
