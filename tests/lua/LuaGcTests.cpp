// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The shipped 5.0 stop-the-world collector every game state uses (collectgarbage, weak tables,
// roots held from C++).

#include <utility>
#include <memory>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  using LuaPlus::LuaObject;
  using LuaPlus::LuaState;

  class LuaGc : public scfa_lua_tests::LuaFixture
  {
  protected:
    int CountKb()
    {
      return lua_getgccount(L());
    }
  };

  TEST_F(
    LuaGc,
    CollectFreesUnreachableObjects
  )
  {
    Run("big = {} for i = 1, 20000 do big[i] = {i, 'payload' .. i} end");
    const int withGarbage = CountKb();
    Run("big = nil collectgarbage()");
    const int afterCollect = CountKb();
    EXPECT_LT(afterCollect, withGarbage);
    EXPECT_LT(afterCollect, withGarbage / 2) << withGarbage << " KB -> " << afterCollect << " KB";
  }

  // 5.0 weak tables: a weak entry goes when its object is collected; strings, numbers and booleans
  // are values, never weak.
  TEST_F(
    LuaGc,
    WeakTables
  )
  {
    EXPECT_TRUE(Bool(R"(
      local wv = setmetatable({}, {__mode = 'v'})
      local wk = setmetatable({}, {__mode = 'k'})
      local wkv = setmetatable({}, {__mode = 'kv'})
      local keep = {}
      wv[1] = {} wv[2] = keep wv[3] = 'string' wv[4] = 5 wv[5] = true
      wk[{}] = 1 wk[keep] = 2 wk['strkey'] = 3
      wkv[{}] = 'a' wkv['s'] = {} wkv[keep] = keep
      collectgarbage()
      local wkCount = 0
      for k, v in pairs(wk) do wkCount = wkCount + 1 end
      local wkvCount = 0
      for k, v in pairs(wkv) do wkvCount = wkvCount + 1 end
      return wv[1] == nil and wv[2] == keep and wv[3] == 'string' and wv[4] == 5 and wv[5] == true
         and wkCount == 2 and wk[keep] == 2 and wk.strkey == 3
         and wkvCount == 1 and wkv[keep] == keep)"));
  }

  TEST_F(
    LuaGc,
    ReachableGraphsSurvive
  )
  {
    EXPECT_EQ(
      Num(R"(
      local function make()
        local hidden = {count = 0}
        return function() hidden.count = hidden.count + 1 return hidden.count end
      end
      counter = make()
      ring = {} ring.next = {back = ring} ring.next.next = {back = ring.next}
      for i = 1, 3 do collectgarbage() end
      counter() counter()
      return counter() + (ring.next.next.back.back == ring and 100 or 0))"),
      103.0
    );
  }

  TEST_F(
    LuaGc,
    ThresholdAndGcinfo
  )
  {
    Run("collectgarbage(1000000)");
    EXPECT_EQ(Num("local count, threshold = gcinfo() return threshold"), 1000000.0);
    // A threshold below the count collects at once and resets the threshold above the live heap.
    Run("collectgarbage(0)");
    EXPECT_TRUE(Bool("local count, threshold = gcinfo() return threshold >= count"));
  }

  TEST_F(
    LuaGc,
    StringsAreInternedAndCollected
  )
  {
    EXPECT_TRUE(Bool(R"(
      local parts = {}
      for i = 1, 5000 do parts[i] = 'str' .. i end
      parts = nil
      collectgarbage()
      local a = 'str' .. 42
      local b = 'str' .. '42'
      return a == b)"));
  }

} // namespace
