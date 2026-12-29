// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The Lua side of an exact save (replay keyframes, a rejoin, multiplayer saves). The game that goes on from one has to
// walk every table in the same order as the game that was saved, so both must drop the same objects at the same
// collection: the restore keeps what the saved game would have kept until then.

#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"
#include "lua/LuaGcSwitches.h"
#include "moho/sim/CPlatoon.h"
#include "moho/sim/SimArchiveMode.h"
#include "moho/sim/SimThreadRole.h"
#include "moho/sim/SimWorkerPool.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"

namespace
{
  class LuaKeyframe : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run("collectgarbage(1048576)"); // no collection but the ones a test asks for
    }
  };

  // `t[k] = nil` leaves the key in its slot until the next collection, and setting it again before that reuses the
  // slot. The saved game did not run the collection that ends a restore.
  TEST_F(
    LuaKeyframe,
    RestoreCollectionKeepsTheSlotsOfRemovedKeys
  )
  {
    const char* const removeKeys = R"(
      tables = {}
      for i = 1, 40 do
        tables[i] = {}
        for k = 1, 7 do tables[i]['id' .. i .. '_' .. k] = k end
        for k = 2, 6 do tables[i]['id' .. i .. '_' .. k] = nil end
      end)";
    const char* const orderAfterSettingThemAgain = R"(
      local order = ''
      for i = 1, 40 do
        for k = 6, 2, -1 do tables[i]['id' .. i .. '_' .. k] = k end
        for k = 8, 9 do tables[i]['id' .. i .. '_' .. k] = k end
        for key in tables[i] do order = order .. key .. ' ' end
      end
      return order)";

    Run(removeKeys);
    const std::string expected = Str(orderAfterSettingThemAgain);
    Run("tables = nil collectgarbage() collectgarbage(1048576)");

    Run(removeKeys);
    lua_collectkeepingweaktables(L());
    Run("collectgarbage(1048576)");
    EXPECT_EQ(Str(orderAfterSettingThemAgain), expected);
  }

  // The keys are kept for that one collection only: the next one frees them, as in the saved game.
  TEST_F(
    LuaKeyframe,
    RemovedKeysGoAtTheNextCollection
  )
  {
    Run("t = {} for i = 1, 20000 do t['a removed key ' .. i] = true end for k in t do t[k] = nil end");
    lua_collectkeepingweaktables(L());
    const int kept = lua_getgccount(L());
    Run("collectgarbage()");
    EXPECT_LT(lua_getgccount(L()), kept - 500);
  }

  // GetPlatoonUnits' table stays with the platoon after a change makes it out of date, and with it the Lua objects of
  // units that have died: they leave the weak tables that name them only once the platoon lets go of the table.
  TEST_F(
    LuaKeyframe,
    PlatoonKeepsItsOutdatedUnitTable
  )
  {
    moho::CPlatoon saved;
    saved.mLuaUnitList = Run("return {{name = 'dead unit'}}");
    saved.mHasLuaList = false;
    moho::CPlatoon withoutTable;

    const auto text = std::make_shared<std::stringstream>();
    moho::CPlatoon restored;
    moho::CPlatoon restoredWithoutTable;
    restoredWithoutTable.mHasLuaList = true;
    moho::gSimExactArchive.store(true);
    {
      const std::unique_ptr<scfa::WriteArchive> archive(scfa::CreateTextWriteArchive(text));
      archive->PreCreatedPtr(scfa::MakeRRef<LuaPlus::LuaState>(&state));
      saved.MemberSerialize(archive.get());
      withoutTable.MemberSerialize(archive.get());
      archive->Close();
    }
    {
      const std::unique_ptr<scfa::ReadArchive> archive(scfa::CreateTextReadArchive(text));
      archive->TrackPointer(scfa::MakeRRef<LuaPlus::LuaState>(&state));
      restored.MemberDeserialize(archive.get());
      restoredWithoutTable.MemberDeserialize(archive.get());
    }
    moho::gSimExactArchive.store(false);

    EXPECT_FALSE(restored.mHasLuaList);
    ASSERT_TRUE(restored.mLuaUnitList.IsTable());
    EXPECT_STREQ(restored.mLuaUnitList[1]["name"].GetString(), "dead unit");
    EXPECT_FALSE(restoredWithoutTable.mHasLuaList);
    EXPECT_EQ(restoredWithoutTable.mLuaUnitList.m_state, nullptr);
  }

  /// Saves a waiting coroutine with a function that uses its local, loads both, drops the coroutine and collects.
  /// Returns what the function then finds in the local.
  std::string LocalOfADroppedCoroutineAfterALoad()
  {
    std::string found;
    std::thread sim([&found] {
      moho::tIsSimThread = true;
      LuaPlus::LuaState state(LuaPlus::LuaState::LIB_BASE);
      lua_State* const lua = state.GetCState();
      const auto run = [lua](const char* const source) {
        ASSERT_EQ(luaL_loadbuffer(lua, source, std::char_traits<char>::length(source), "=test"), 0);
        ASSERT_EQ(LuaCallProtected(lua, 0, 0), 0) << lua_tostring(lua, -1);
      };
      run(R"(
        collectgarbage(1048576)
        __serialize_name_for_object = {[coroutine.yield] = 'yield', [_G] = 'globals'}
        __serialize_object_for_name = {yield = coroutine.yield, globals = _G}
        pair = {}
        pair[1] = coroutine.create(function()
          local kept = {name = 'kept'}
          pair[2] = function() return kept end
          coroutine.yield()
        end)
        coroutine.resume(pair[1]))");
      const auto text = std::make_shared<std::stringstream>();
      moho::gSimExactArchive.store(true);
      {
        moho::CPlatoon saved; // it has a table to save
        saved.mLuaUnitList = state.GetGlobal("pair");
        const std::unique_ptr<scfa::WriteArchive> archive(scfa::CreateTextWriteArchive(text));
        archive->PreCreatedPtr(scfa::MakeRRef<LuaPlus::LuaState>(&state));
        saved.MemberSerialize(archive.get());
        archive->Close();
      }
      run("pair = nil collectgarbage() collectgarbage() collectgarbage(1048576)");
      {
        moho::CPlatoon restored;
        const std::unique_ptr<scfa::ReadArchive> archive(scfa::CreateTextReadArchive(text));
        archive->TrackPointer(scfa::MakeRRef<LuaPlus::LuaState>(&state));
        restored.MemberDeserialize(archive.get());
        state.GetGlobals().SetObject("pair", restored.mLuaUnitList);
      }
      moho::gSimExactArchive.store(false);
      run(R"(
        assert(type(pair[1]) == 'thread' and pair[2]().name == 'kept')
        pair[1] = nil
        collectgarbage()
        others = {}
        for i = 1, 5000 do others[i] = {name = 'other'} end
        found = tostring(pair[2]().name))");
      const LuaPlus::LuaObject name = state.GetGlobal("found");
      found = name.IsString() ? name.GetString() : "";
    });
    sim.join();
    return found;
  }

  // A function keeps the local of a coroutine that was loaded waiting and is dropped before the next collection, as it
  // does in the saved game.
  TEST_F(
    LuaKeyframe,
    ALoadedCoroutinesLocalStaysForTheFunctionThatUsesIt
  )
  {
    const int workers = moho::sim_Workers;
    const bool update = moho::lua_GcUpdate;
    const bool check = moho::lua_GcCheck;
    moho::lua_GcCheck = true;
    for (const int count : {0, 3}) {
      for (const bool updates : {true, false}) {
        SCOPED_TRACE(std::to_string(count) + (updates ? " workers, marks updated" : " workers, full marks"));
        moho::sim_Workers = count;
        moho::lua_GcUpdate = updates;
        EXPECT_EQ(LocalOfADroppedCoroutineAfterALoad(), "kept");
      }
    }
    moho::sim_Workers = workers;
    moho::lua_GcUpdate = update;
    moho::lua_GcCheck = check;
  }
} // namespace
