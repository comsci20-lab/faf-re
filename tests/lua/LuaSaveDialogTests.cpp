// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The save and load window of the updated look (data/scfa/modules/lua/ui/game/saveglass.lua): which files it lists and
// in what order, and the hook that opens it in place of the original dialog (data/scfa/lua/ui/dialogs/saveload.lua).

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

  class LuaSaveDialog : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run(R"(
        warned = {}
        function LOG() end
        function WARN(text) table.insert(warned, text) end
        modules = {
          ['/scfa/modules/lua/ui/remaster/vector.lua'] = { Parts = {} },
          ['/scfa/modules/lua/ui/remaster/glass.lua'] = {},
          ['/scfa/modules/lua/ui/uiscale.lua'] = { Fitted = function(w, h, build) fitted = w .. 'x' .. h return build() end },
        }
        function import(path) return modules[path] or {} end
        -- A module of the game's in an environment of its own, as its import makes it.
        function Load(source)
          local env = setmetatable({}, { __index = _G })
          local module = assert(loadstring(source))
          setfenv(module, env)
          module()
          return env
        end
      )");
      Give("saveSource", LuaFile(SCFA_GAME_UI_LUA_DIR "/saveglass.lua"));
      Give("hookSource", LuaFile(SCFA_HOOK_LUA_DIR "/ui/dialogs/saveload.lua"));
      Run(R"(
        save = Load(saveSource)
        files = { Draiget = { 'beta', 'Alpha' }, Kazbek_77 = { 'alpha' } }
        times = { beta = 30, Alpha = 10, alpha = 20 }
        function Info(owner, name)
          return { TimeStamp = times[name], WriteTime = { year = 2026, month = 1, mday = 2, hour = 3, minute = 4, second = 5 } }
        end
        -- What `mine` (a profile's name, or nil) lists, sorted, as owner/name.
        function Listed(mine, field, ascending)
          local out = {}
          for _, entry in save.Sort(save.Collect(files, mine, Info), field, ascending) do
            table.insert(out, entry.owner .. '/' .. entry.name)
          end
          return table.concat(out, ' ')
        end
        -- The dialog module with the hook appended, as the game loads it: which dialog CreateSaveDialog opens.
        function Dialog()
          return Load([[
            local dlg = false
            local function CreateDialog(over, isLoad) return isLoad and 'faf load' or 'faf save' end
            function CreateSaveDialog(parent) dlg = CreateDialog(parent, false) return dlg end
            function CreateLoadDialog(parent) dlg = CreateDialog(parent, true) return dlg end
          ]] .. '\n' .. hookSource)
        end
        available = true
        modules['/scfa/modules/lua/ui/game/glasswin.lua'] = { Available = function() return available end }
        modules['/scfa/modules/lua/ui/game/saveglass.lua'] = {
          Open = function(over, isLoad)
            if broken then error('no drawing', 0) end
            return isLoad and 'glass load' or 'glass save'
          end,
          Abandon = function() abandoned = true end,
        }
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
    LuaSaveDialog,
    ListsOnlyTheProfilesOwnFilesWhateverTheCaseOfItsName
  )
  {
    EXPECT_EQ(Str("return Listed('draiget', 'name', true)"), "Draiget/Alpha Draiget/beta");
    EXPECT_EQ(Str("return Listed('nobody', 'name', true)"), "");
    EXPECT_EQ(Str("return save.Collect(files, 'Kazbek_77', Info)[1].date"), "2026-01-02 03:04");
    // A file that is gone by the time it is read has no date and sorts as the oldest.
    EXPECT_EQ(Str("return save.Collect(files, 'Kazbek_77', function() return nil end)[1].date"), "");
  }

  TEST_F(
    LuaSaveDialog,
    SortsByNameOwnerOrTimeBothWays
  )
  {
    EXPECT_EQ(Str("return Listed(nil, 'name', true)"), "Draiget/Alpha Kazbek_77/alpha Draiget/beta");
    EXPECT_EQ(Str("return Listed(nil, 'owner', false)"), "Kazbek_77/alpha Draiget/Alpha Draiget/beta");
    EXPECT_EQ(Str("return Listed(nil, 'stamp', false)"), "Draiget/beta Kazbek_77/alpha Draiget/Alpha");
    EXPECT_EQ(Str("return Listed(nil, 'stamp', true)"), "Draiget/Alpha Kazbek_77/alpha Draiget/beta");
  }

  TEST_F(
    LuaSaveDialog,
    TheUpdatedLookOpensItsOwnWindow
  )
  {
    EXPECT_EQ(Str("return Dialog().CreateSaveDialog({})"), "glass save");
    EXPECT_EQ(Str("return Dialog().CreateLoadDialog({})"), "glass load");
  }

  TEST_F(
    LuaSaveDialog,
    TheOriginalDialogStaysForTheOriginalLookAndTheMenusOwnScreen
  )
  {
    EXPECT_EQ(Str("available = false return Dialog().CreateSaveDialog({})"), "faf save");
    EXPECT_EQ(Str("return fitted"), "740x620");
    EXPECT_EQ(Str("available = true return Dialog().CreateLoadDialog(nil)"), "faf load");
  }

  TEST_F(
    LuaSaveDialog,
    AWindowThatFailsIsTakenDownAndTheOriginalOneOpens
  )
  {
    EXPECT_EQ(Str("broken = true return Dialog().CreateSaveDialog({})"), "faf save");
    EXPECT_TRUE(Bool("return abandoned and table.getn(warned) == 1"));
  }
} // namespace
