// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// lua_GcUpdate: a sim collection that updates the last one's marks keeps, finalizes and frees what a full mark would.
// lua_GcCheck compares every collection here with a separate walk of the whole heap.

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstring>
#include <functional>
#include <memory>
#include <mutex>
#include <numeric>
#include <semaphore>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "LuaTestSupport.h"
#include "lua/LuaGcSwitches.h"
#include "lua/LuaRuntimeTypes.h"
#include "moho/sim/SimThreadRole.h"
#include "moho/sim/SimWorkerPool.h"
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/utils/Logging.h"

namespace moho
{
  extern bool lua_LeanInterpreter; // LuaObjectBaseLib.inl
}

namespace
{
  using LuaPlus::LuaObject;
  using LuaPlus::LuaState;

  /** Counts the differences lua_GcCheck reports, and what a sweep finds wrong with its places to split the lists at. */
  class CheckLog final : public scfa::LogTarget
  {
  public:
    CheckLog()
      : scfa::LogTarget(true)
    {}

    void OnMessage(
      const scfa::LogSeverity,
      const fa::string& message,
      const fa::vector<fa::string>&,
      const int
    ) override
    {
      const std::string_view text(message.c_str());
      std::lock_guard lock(mLock);
      if (text.contains("[GCCHECK] ") || text.contains("out of date")) {
        ++differences;
        if (first.empty()) {
          first = text;
        }
      }
      outliving += text.contains("[GCCHECK-THREAD] ") ? 1 : 0;
    }

    int differences = 0;
    int outliving = 0; // functions that keep locals of dropped coroutines
    std::string first;

  private:
    std::mutex mLock;
  };

  /** A userdata payload whose destructor, the finalizer, notes its id. */
  std::vector<int> sFinalized;
  std::function<void(int)> sOnFinalize; // the rest of the finalizer

  struct Counted
  {
    int id = 0;
  };

  class CountedType final : public scfa::RType
  {
  public:
    CountedType()
    {
      size_ = sizeof(Counted);
      ctorRefFunc_ = [](void* const memory) {
        return scfa::RRef{new (memory) Counted(), &Instance()};
      };
      dtrFunc_ = [](void* const memory) {
        sFinalized.push_back(static_cast<Counted*>(memory)->id);
        if (sOnFinalize) {
          sOnFinalize(sFinalized.back());
        }
      };
    }

    [[nodiscard]] const char* GetName() const override
    {
      return "LuaGcUpdateCounted";
    }

    static CountedType& Instance()
    {
      static CountedType instance;
      return instance;
    }
  };

  // A program that changes its heap in every way a script can, then collects; the numbers come from its own generator.
  // It uses objects as keys, and when a table with such keys grows depends on their addresses, which no two states have
  // in common. `named` puts a name in place of each: from then on its heap has the same size, byte for byte.
  constexpr const char* kProgram = R"(
    local seed = 12345
    local function rnd(n) seed = math.mod(seed * 1103 + 12289, 1048573) return math.mod(seed, n) + 1 end
    slots = {}
    weak = { setmetatable({}, {__mode = 'k'}), setmetatable({}, {__mode = 'v'}), setmetatable({}, {__mode = 'kv'}) }
    classes = {}
    for i = 1, 6 do classes[i] = { name = 'class' .. i } classes[i].__index = classes[i] end
    threads = {}
    local function pick() return slots[rnd(400)] end
    local made = 0
    local function key(b) if named then return 'o' .. (b.n or 0) end return b end
    local ops = {
      function()
        local i = rnd(400)
        slots[i] = { rnd(100), 'text' .. rnd(3000) }
        if named then made = math.mod(made + 1, 60) slots[i].n = made end
      end,
      function() slots[rnd(400)] = nil end,
      function() local a, b = pick(), pick() if a then a.link = b end end,
      function() local a, b = pick(), pick() if a and b then a[key(b)] = 'key' .. rnd(500) end end,
      function() local a, b = pick(), pick() if a and b then a[key(b)] = nil end end,
      function() local a = pick() if a then a['k' .. rnd(60)] = {} end end,
      function() local a = pick() if a then a['k' .. rnd(60)] = nil end end,
      function() local a = pick() if a then setmetatable(a, classes[rnd(6)]) end end,
      function() local a = pick() if a then a.self = a a.ring = { back = a } end end,
      function() local a, b = pick(), pick() if a and b then weak[1][key(a)] = { of = b } end end,
      function() local a = pick() if a then weak[2][rnd(200)] = a end end,
      function() local a, b = pick(), pick() if a and b then weak[3][key(a)] = b weak[3]['s' .. rnd(90)] = b end end,
      function() weak[1]['name' .. rnd(200)] = 'value' .. rnd(200) weak[2]['n' .. rnd(50)] = {} end,
      function() -- closures sharing an upvalue that is written after the collection
        local held = pick()
        local i = rnd(400)
        slots[i] = { get = function() return held end, set = function(v) held = v end }
      end,
      function() local a = pick() if a and a.set then a.set(pick()) end end,
      function() -- a coroutine that waits with values on its stack
        local mine = { pick() }
        local co = coroutine.create(function(x) while true do local y = { x, mine } x = coroutine.yield(y[1]) end end)
        threads[rnd(40)] = co
      end,
      function() local co = threads[rnd(40)] if co then coroutine.resume(co, pick()) end end,
      function() threads[rnd(40)] = nil end,
      function() local a = pick() if a then a.f = loadstring('local a = "c' .. rnd(400) .. '" return function() return a end') end end,
      function() local a = pick() if a and a.f then a.g = a.f() a.f = nil end end,
      function() classes[rnd(6)]['m' .. rnd(20)] = function() end end,
      function() for i = 1, 40 do local t = { {} } end end,
    }
    function round(n) for i = 1, n do ops[rnd(table.getn(ops))]() end collectgarbage() end
  )";

  /// kProgram for the tests that compare the heap's size between two states.
  const std::string kSizedProgram = std::string("named = true ") + kProgram;

  /** Whether two runs gave the same numbers; else says where they part. */
  testing::AssertionResult Same(
    const std::vector<int>& one,
    const std::vector<int>& other
  )
  {
    const auto at = std::ranges::mismatch(one, other);
    if (at.in1 == one.end() && at.in2 == other.end()) {
      return testing::AssertionSuccess();
    }
    return testing::AssertionFailure() << "number " << at.in1 - one.begin() << " of " << one.size() << " and "
                                       << other.size() << " differs: " << (at.in1 != one.end() ? *at.in1 : -1) << ", "
                                       << (at.in2 != other.end() ? *at.in2 : -1);
  }

  /** Waits for the thread between two collections to give all memory back. */
  [[nodiscard]] bool MemoryIsGone()
  {
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(20);
    while (moho::LuaGcUpdateGetStats().memory != 0u && std::chrono::steady_clock::now() < end) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return moho::LuaGcUpdateGetStats().memory == 0u;
  }

  struct LuaGcUpdate : testing::Test
  {
    /** Runs `body(state)` as the sim, with workers, every collection compared; returns the differences. */
    template <class Body>
    int Compared(
      Body&& body
    )
    {
      CheckLog log;
      std::thread sim([&] {
        moho::tIsSimThread = true;
        LuaState state(LuaState::LIB_BASE);
        body(state);
      });
      sim.join();
      first = log.first;
      outliving = log.outliving;
      return log.differences;
    }

    static void Run(
      LuaState& state,
      const std::string& source
    )
    {
      lua_State* const lua = state.GetCState();
      ASSERT_EQ(luaL_loadbuffer(lua, source.c_str(), source.size(), "=test"), 0) << lua_tostring(lua, -1);
      ASSERT_EQ(LuaCallProtected(lua, 0, 0), 0) << lua_tostring(lua, -1);
    }

    /// Small collections until memory went back `times` times. A fixed number of them isn't enough: while the thread
    /// between them gets no core, each can mark a whole table again, and then it counts as a large one.
    void CollectUntilGivenBack(
      LuaState& state,
      const long times
    ) const
    {
      for (int i = 0; i < 1000 && Stats().giveBacks < times; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        Run(state, "collectgarbage()");
      }
    }

    void SetUp() override
    {
#if INTPTR_MAX == INT32_MAX
      GTEST_SKIP() << "64-bit only";
#endif
      moho::sim_Workers = 3;
      moho::lua_GcWorkers = 0;
      moho::lua_GcCheck = true;
      moho::lua_GcUpdate = true;
      EXPECT_TRUE(MemoryIsGone()); // else the last test's large collections still count for this one's give-backs
      mStart = moho::LuaGcUpdateGetStats();
      sFinalized.clear();
      sOnFinalize = nullptr;
    }

    void TearDown() override
    {
      moho::sim_Workers = mWorkers;
      moho::lua_GcWorkers = mCollectors;
      moho::lua_GcCheck = mCheck;
      moho::lua_GcUpdate = mUpdate;
      moho::lua_GcSideMarks = mSideMarks;
      moho::gLuaGcUpdateListSegments = mSegments;
      moho::gLuaGcUpdateBytes = 0;
      moho::gLuaGcUpdateHoldUs = 0;
      moho::gLuaGcUpdateHoldGiveBackUs = 0;
      moho::gLuaGcUpdateTidyFails = 0;
    }

    [[nodiscard]] moho::SLuaGcUpdateStats Stats() const
    {
      const moho::SLuaGcUpdateStats now = moho::LuaGcUpdateGetStats();
      return {
        now.collections - mStart.collections,
        now.fullMarks - mStart.fullMarks,
        now.failures - mStart.failures,
        now.spreads - mStart.spreads,
        now.rereads - mStart.rereads,
        now.checked - mStart.checked,
        now.unchecked - mStart.unchecked,
        now.memory,
        now.scratch,
        now.room,
        now.giveBacks - mStart.giveBacks
      };
    }

    std::string first; // the first difference
    int outliving = 0; // functions that keep locals of dropped coroutines

  private:
    const int mWorkers = moho::sim_Workers;
    const int mCollectors = moho::lua_GcWorkers;
    const bool mCheck = moho::lua_GcCheck;
    const bool mUpdate = moho::lua_GcUpdate;
    const bool mSideMarks = moho::lua_GcSideMarks;
    const unsigned mSegments = moho::gLuaGcUpdateListSegments;
    moho::SLuaGcUpdateStats mStart{};
  };

  TEST_F(
    LuaGcUpdate,
    EveryKindOfChangeGivesTheFullMarksResult
  )
  {
    const int differences = Compared([](LuaState& state) {
      Run(state, kProgram);
      Run(state, "for i = 1, 400 do round(300) end round(20000) for i = 1, 50 do round(5) end");
    });
    EXPECT_EQ(differences, 0) << first;
    EXPECT_GE(Stats().collections, 450);             // a heap's first collection runs the shipped way
    EXPECT_EQ(Stats().checked, Stats().collections); // and each was compared
    EXPECT_LE(Stats().fullMarks, 3) << "the marks were not kept between collections";
    EXPECT_EQ(Stats().failures, 0);
  }

  // The same program with and without it: the same bytes counted after every collection, so the same next one.
  TEST_F(
    LuaGcUpdate,
    TheHeapCountsAreTheShippedOnes
  )
  {
    std::vector<int> counts[2];
    for (int update = 0; update < 2; ++update) {
      moho::lua_GcUpdate = update != 0;
      EXPECT_EQ(
        Compared([&](LuaState& state) {
        Run(state, kSizedProgram);
        for (int i = 0; i < 120; ++i) {
          Run(state, "round(400)");
          counts[update].push_back(static_cast<int>(state.GetCState()->l_G->nblocks));
          counts[update].push_back(static_cast<int>(state.GetCState()->l_G->GCthreshold));
        }
      }),
        0
      ) << first;
    }
    EXPECT_TRUE(Same(counts[0], counts[1]));
  }

  TEST_F(
    LuaGcUpdate,
    BigTablesAreReadInRanges
  )
  {
    EXPECT_EQ(
      Compared([](LuaState& state) {
      Run(state, R"(
        big = {} for i = 1, 40000 do big[i] = { i } big['k' .. i] = { i } end
        weak = setmetatable({}, { __mode = 'v' }) for i = 1, 40000 do weak[i] = big[i] weak['w' .. i] = big['k' .. i] end
        collectgarbage()
        for r = 1, 12 do
          for i = r, 40000, 17 do big[i] = nil big['k' .. i] = nil end
          for i = r, 40000, 23 do big[i] = { r } end
          collectgarbage()
          for i = 1, 40000 do assert(weak[i] == nil or weak[i] == big[i]) end
        end
      )");
    }),
      0
    ) << first;
    EXPECT_EQ(Stats().fullMarks, 1);
  }

  // A table that becomes weak, or strong again, by a write to its metatable alone.
  TEST_F(
    LuaGcUpdate,
    AChangedModeIsSeen
  )
  {
    EXPECT_EQ(
      Compared([](LuaState& state) {
      Run(state, R"(
        local meta = {}
        held = setmetatable({}, meta)
        for i = 1, 50 do held[i] = { i } end
        collectgarbage() collectgarbage()
        assert(held[1])
        meta.__mode = 'v'
        collectgarbage()
        assert(held[1] == nil and held[50] == nil)
        for i = 1, 50 do held[i] = { i } end
        meta.__mode = nil
        collectgarbage() collectgarbage()
        assert(held[1] and held[50])
      )");
    }),
      0
    ) << first;
    EXPECT_GE(Stats().fullMarks, 3); // the first, and one for each change
  }

  // Two objects that name each other lose the container they were found through; another one names the second. Were
  // each made the other's parent, both would stay when that one lets go.
  TEST_F(
    LuaGcUpdate,
    ARingFoundThroughAnotherContainerIsStillFreed
  )
  {
    EXPECT_EQ(
      Compared([](LuaState& state) {
      Run(state, R"(
        watch = setmetatable({}, { __mode = 'v' })
        first = {} second = {}
        for i = 1, 5000 do
          local u, v = {}, {}
          u.other = v v.other = u
          first[i] = u watch[i] = u
        end
        collectgarbage()
        for i = 1, 5000 do second[i] = first[i].other first[i] = nil end
        for r = 1, 3 do
          collectgarbage()
          for i = 1, 5000 do assert(watch[i] == second[i].other) end
        end
        for i = 1, 5000, 2 do second[i] = nil end
        collectgarbage()
        for i = 1, 5000 do assert((watch[i] == nil) == (math.mod(i, 2) == 1)) end
        -- the same with a chain below each, through containers that change places at every collection
        for r = 1, 20 do
          for i = 1, 5000 do first[i], second[i] = second[i], first[i] end
          first[math.mod(r * 37, 5000) + 1] = nil second[math.mod(r * 37, 5000) + 1] = nil
          collectgarbage()
        end
        first = nil second = nil
        collectgarbage()
        assert(next(watch) == nil)
      )");
    }),
      0
    ) << first;
    EXPECT_EQ(Stats().fullMarks, 1);
  }

  // 29,524 tables below a chain of 3,000: by its end the threads without work have left, and come back for the rest.
  TEST_F(
    LuaGcUpdate,
    ABranchBelowAChainBringsTheThreadsBack
  )
  {
    EXPECT_EQ(
      Compared([](LuaState& state) {
      Run(state, R"(
        local function branch(depth)
          local t = {}
          if depth > 0 then for i = 1, 3 do t[i] = branch(depth - 1) end end
          return t
        end
        local top = branch(9)
        for i = 1, 3000 do top = { top } end
        first = { held = top } second = {} top = nil
        collectgarbage()
        for r = 1, 8 do
          second.held, first.held = first.held, nil
          collectgarbage()
          first, second = second, first
        end
        first.held[1][1] = nil
        collectgarbage()
        first = nil
        collectgarbage()
      )");
    }),
      0
    ) << first;
    EXPECT_EQ(Stats().fullMarks, 1);
    EXPECT_GT(Stats().spreads, 0);
  }

  // The heap triples between two collections, so its side tables are put in place meanwhile.
  TEST_F(
    LuaGcUpdate,
    AHeapThatGrowsBetweenCollections
  )
  {
    EXPECT_EQ(
      Compared([](LuaState& state) {
      Run(state, R"(
        all = {}
        local count = 0
        for r = 1, 5 do
          for i = 1, 20000 * r do count = count + 1 all[count] = { i, { r } } end
          collectgarbage()
          assert(all[1][2][1] == 1 and all[count][2][1] == r)
        end
        all = nil
        collectgarbage()
      )");
    }),
      0
    ) << first;
    EXPECT_EQ(Stats().fullMarks, 1);
    EXPECT_EQ(Stats().failures, 0);
  }

  // Userdata, their finalizers and the order of those, and values only C++ holds.
  TEST_F(
    LuaGcUpdate,
    FinalizersRunInTheShippedOrder
  )
  {
    std::vector<int> order[2];
    for (int update = 0; update < 2; ++update) {
      moho::lua_GcUpdate = update != 0;
      sFinalized.clear();
      EXPECT_EQ(
        Compared([&](LuaState& state) {
        std::vector<LuaObject> held(64);
        LuaObject table;
        table.AssignNewTable(&state, 0, 0);
        LuaObject metatable;
        for (int id = 1; id <= 6000; ++id) {
          LuaObject userdata;
          const scfa::RRef ref = userdata.AssignNewUserData(&state, &CountedType::Instance());
          static_cast<Counted*>(ref.mObj)->id = id;
          if (id % 7 == 0) {
            metatable.AssignNewTable(&state, 0, 0);
          }
          if (id % 3 == 0 && id >= 7) {
            userdata.SetMetaTable(metatable); // only the userdata may hold it later
          }
          if (id % 2 == 0) {
            table.SetObject(id % 500 + 1, userdata);
          }
          if (id % 5 == 0) {
            held[static_cast<std::size_t>(id) % held.size()] = userdata;
          }
          if (id % 100 == 0) {
            Run(state, "collectgarbage()");
          }
        }
      }),
        0
      ) << first;
      order[update] = sFinalized;
    }
    EXPECT_FALSE(order[0].empty());
    EXPECT_EQ(order[0], order[1]);
  }

  // A finalizer that changes the heap and collects while others still wait for theirs.
  TEST_F(
    LuaGcUpdate,
    ACollectionInsideAFinalizer
  )
  {
    std::vector<int> results[2];
    for (int update = 0; update < 2; ++update) {
      moho::lua_GcUpdate = update != 0;
      sFinalized.clear();
      EXPECT_EQ(
        Compared([&](LuaState& state) {
        lua_State* const lua = state.GetCState();
        Run(state, kProgram);
        Run(state, "keyed = setmetatable({}, { __mode = 'k' }) round(300)");
        sOnFinalize = [&](const int id) {
          if (id % 10 == 0) {
            Run(state, "made = { made } round(20)"); // it ends with a collection
          } else if (id % 10 == 5) {
            Run(state, "for key, value in keyed do assert(value.id) end"); // those waiting are still there as keys
          }
        };
        for (int id = 1; id <= 3000; ++id) {
          {
            LuaObject userdata;
            const scfa::RRef ref = userdata.AssignNewUserData(&state, &CountedType::Instance());
            static_cast<Counted*>(ref.mObj)->id = id;
            LuaObject metatable; // only the userdata holds it, and what is below it
            metatable.AssignNewTable(&state, 0, 0);
            LuaObject below;
            below.AssignNewTable(&state, 0, 0);
            below.SetInteger("id", id);
            metatable.SetObject("below", below);
            userdata.SetMetaTable(metatable);
            state.GetGlobal("keyed").SetObject(userdata, below);
          }
          if (id % 60 == 0) {
            Run(state, "round(100)");
            results[update].push_back(static_cast<int>(lua->l_G->nblocks));
            results[update].push_back(static_cast<int>(sFinalized.size()));
          }
        }
        sOnFinalize = nullptr;
      }),
        0
      ) << first;
      results[update].insert(results[update].end(), sFinalized.begin(), sFinalized.end());
    }
    EXPECT_EQ(results[0], results[1]);
    EXPECT_GE(results[0].size(), 3000u);
    EXPECT_GE(Stats().collections, 10);
  }

  // The kept edge lists outgrow what they may take: the shipped mark runs, and the updates go on once there is room.
  TEST_F(
    LuaGcUpdate,
    WithoutRoomForItsListsTheShippedMarkRuns
  )
  {
    EXPECT_EQ(
      Compared([](LuaState& state) {
      Run(state, "all = {} for i = 1, 120000 do all[i] = { { i } } end collectgarbage() collectgarbage()");
      moho::gLuaGcUpdateListSegments = 6u;
      Run(
        state,
        "local a = {} for r = 1, 2 do for i = 1, 120000 do"
        " all[i] = { { i }, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a }"
        " end collectgarbage() end" // more references than the spare lists take for a heap of that size
      );
      moho::gLuaGcUpdateListSegments = 1280u;
      Run(state, "for r = 1, 4 do for i = r, 120000, 9 do all[i] = { { i } } end collectgarbage() end");
      Run(state, "for i = 1, 120000 do assert(all[i][1][1] == i) end");
    }),
      0
    ) << first;
    EXPECT_GE(Stats().failures, 1);
    EXPECT_GE(Stats().fullMarks, 2);
    EXPECT_LT(Stats().fullMarks, Stats().collections);
  }

  // The room ends while the thread between two collections moves a list, whose first part then stands there twice: the
  // kept data are given up, nothing compares them, the next collection marks everything and the heap is the shipped
  // one.
  TEST_F(
    LuaGcUpdate,
    ATidyingWithoutRoomGivesTheMarksUp
  )
  {
    std::vector<int> heap[2];
    for (int update = 0; update < 2; ++update) {
      moho::lua_GcUpdate = update != 0;
      sFinalized.clear();
      const int differences = Compared([&](LuaState& state) {
        moho::SLuaGcUpdateStats last = Stats();
        bool gaveUp = false; // after the last collection
        const auto collect = [&](const std::string& change) {
          Run(state, "collectgarbage(1000000)"); // else a collection on the way: `gaveUp` is about the last one
          Run(state, change);
          Run(state, "collectgarbage()");
          const moho::SLuaGcUpdateStats now = Stats();
          if (gaveUp && now.collections != last.collections) { // or too little room left it to the shipped mark
            EXPECT_GT(now.fullMarks, last.fullMarks);
          }
          gaveUp = now.unchecked != last.unchecked;
          last = now;
          heap[update].push_back(static_cast<int>(state.GetCState()->l_G->nblocks));
          heap[update].push_back(static_cast<int>(sFinalized.size()));
        };
        const auto change = [&] {
          LuaObject userdata;
          const scfa::RRef ref = userdata.AssignNewUserData(&state, &CountedType::Instance());
          static_cast<Counted*>(ref.mObj)->id = static_cast<int>(heap[update].size());
          state.GetGlobals().SetObject("counted", userdata);
          userdata = LuaObject();
          // The list of `all` is longer than three pieces of the lists' memory; it shares them, as do those of every
          // third table, with lists that go at once.
          collect(R"(
            local one = {}
            all = {}
            for i = 1, 200000 do all[i] = i <= 20000 and { {}, {}, {}, {} } or one end
          )");
          collect("for i = 1, 20000 do if math.mod(i, 3) ~= 0 then for k = 1, 4 do all[i][k] = nil end end end");
          collect("counted = nil");
          collect("for i = 1, 20000, 7 do all[i] = { { i } } end");
          collect("for i = 1, 20000, 7 do assert(all[i][1][1] == i) end");
        };
        change();
        for (const int list : {1, 2, 3, 30, 500}) {
          const long before = Stats().unchecked;
          moho::gLuaGcUpdateTidyFails = update != 0 ? list : 0;
          change(); // five collections, and lua_GcCheck finishes the tidying after every second one: twice is enough
          change();
          EXPECT_EQ(moho::gLuaGcUpdateTidyFails.load(), 0) << list;
          EXPECT_EQ(Stats().unchecked, before + update) << list;
        }
        for (const unsigned room : {5u, 9u, 14u}) { // and for real, where the threads happen to end up
          moho::gLuaGcUpdateListSegments = room;
          change();
          moho::gLuaGcUpdateListSegments = 1280u;
          change();
        }
        heap[update].insert(heap[update].end(), sFinalized.begin(), sFinalized.end());
      });
      EXPECT_EQ(differences, 0) << first;
    }
    EXPECT_TRUE(Same(heap[0], heap[1]));
    EXPECT_GT(Stats().checked, 40);
  }

  /** The memory beside the heap once the thread that makes it ready has stopped. */
  [[nodiscard]] std::size_t SettledMemory()
  {
    std::size_t memory = moho::LuaGcUpdateGetStats().memory;
    for (int same = 0; same < 30;) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
      const std::size_t now = moho::LuaGcUpdateGetStats().memory;
      same = now == memory ? same + 1 : 0;
      memory = now;
    }
    return memory;
  }

  // The room for the lists ends at another place of the mark each time, while the heap goes on changing.
  TEST_F(
    LuaGcUpdate,
    AMarkThatRunsOutOfRoomAnywhere
  )
  {
    constexpr int kLimits = 22;
    EXPECT_EQ(
      Compared([](LuaState& state) {
      Run(state, kProgram);
      Run(state, R"(
        local a = {} more = {}
        for i = 1, 60000 do more[i] = { {}, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a } end
      )");
      for (int limit = 1; limit <= kLimits; ++limit) {
        moho::lua_GcUpdate = false;
        Run(state, "round(100)");
        EXPECT_TRUE(MemoryIsGone()); // what is there may be used beyond the limit
        moho::gLuaGcUpdateListSegments = static_cast<unsigned>(limit);
        moho::lua_GcUpdate = true;
        Run(state, "round(100) round(100) round(100)");
      }
      moho::gLuaGcUpdateListSegments = 1280u;
      Run(state, "for i = 1, 6 do round(100) end for i = 1, 60000 do assert(more[i][25]) end");
    }),
      0
    ) << first;
    EXPECT_EQ(Stats().failures, kLimits);
    EXPECT_GE(Stats().collections, kLimits + 5);
  }

  // A heap that needs more room than there is costs one failed mark, not one at every collection. Once it is clearly
  // smaller, its marks are kept again.
  TEST_F(
    LuaGcUpdate,
    AHeapTooLargeIsTriedOnce
  )
  {
    moho::gLuaGcUpdateListSegments = 6u;
    EXPECT_EQ(
      Compared([this](LuaState& state) {
      Run(state, kProgram);
      Run(state, "all = {} for i = 1, 120000 do all[i] = { { i }, {}, {}, {}, {}, {}, {}, {} } end");
      Run(state, "for i = 1, 12 do round(100) end");
      const moho::SLuaGcUpdateStats failed = Stats();
      EXPECT_GE(failed.failures, 1);
      EXPECT_TRUE(MemoryIsGone());
      Run(state, "for i = 1, 12 do round(100) end");
      EXPECT_EQ(Stats().failures, failed.failures);
      EXPECT_EQ(Stats().collections, failed.collections);
      Run(state, "all = nil for i = 1, 12 do round(100) end"); // the first of them still sees the large heap
      EXPECT_EQ(Stats().failures, failed.failures);
      EXPECT_GE(Stats().collections, failed.collections + 10); // and the second still runs the shipped mark
      EXPECT_EQ(Stats().fullMarks, failed.fullMarks + 1);
    }),
      0
    ) << first;
  }

  // A phone's memory gives its tables and lists less room than a PC's. In a heap beyond it the shipped mark runs.
  TEST_F(
    LuaGcUpdate,
    ASmallComputerGivesItLessRoom
  )
  {
    constexpr std::uint64_t kGiB = std::uint64_t{1} << 30;
    EXPECT_EQ(moho::LuaGcUpdateMaxBytes(0u), std::size_t{512} << 20); // unknown
    EXPECT_EQ(moho::LuaGcUpdateMaxBytes(4u * kGiB), std::size_t{128} << 20);
    EXPECT_EQ(moho::LuaGcUpdateMaxBytes(8u * kGiB), std::size_t{256} << 20);
    EXPECT_EQ(moho::LuaGcUpdateMaxBytes(16u * kGiB), std::size_t{512} << 20);
    EXPECT_EQ(moho::LuaGcUpdateMaxBytes(64u * kGiB), std::size_t{512} << 20);
    EXPECT_EQ(
      Compared([this](LuaState& state) {
      Run(state, "all = {} for i = 1, 120000 do all[i] = { { i } } end for i = 1, 4 do collectgarbage() end");
      const moho::SLuaGcUpdateStats before = Stats();
      EXPECT_GE(before.collections, 2);
      moho::gLuaGcUpdateBytes = std::size_t{1} << 20;
      Run(state, "for r = 1, 4 do for i = r, 120000, 9 do all[i] = { { i } } end collectgarbage() end");
      EXPECT_EQ(Stats().collections, before.collections);
      EXPECT_TRUE(MemoryIsGone());
      Run(state, "for i = 1, 120000 do assert(all[i][1][1] == i) end");
    }),
      0
    ) << first;
  }

  // What only a large collection needed goes back once it was idle for some collections, and the next large one gets it
  // again.
  TEST_F(
    LuaGcUpdate,
    ALargeCollectionsScratchMemoryGoesBack
  )
  {
    EXPECT_EQ(
      Compared([this](LuaState& state) {
      Run(state, kProgram);
      Run(state, "all = {} for i = 1, 60000 do all[i] = { { i } } end for i = 1, 3 do round(100) end");
      const std::size_t settled = Stats().scratch - Stats().room;
      for (int again = 1; again <= 3; ++again) {
        Run(state, "do local some = {} for i = 1, 400000 do some[i] = { i } end end round(100)");
        const std::size_t large = Stats().scratch - Stats().room;
        EXPECT_GT(large, settled * 2u);
        EXPECT_EQ(Stats().giveBacks, again - 1);
        for (int i = 0; i < 12; ++i) {
          Run(state, "round(100)");
        }
        CollectUntilGivenBack(state, again);
        EXPECT_EQ(Stats().giveBacks, again);
        EXPECT_EQ(Stats().room, std::size_t{2} << 20); // the least: one block
        // Not against `settled`: that is up to how many threads took part in the first collections.
        EXPECT_LT(Stats().scratch - Stats().room, large / 2u);
      }
      EXPECT_LE(Stats().fullMarks, 1);
      Run(state, "for i = 1, 60000 do assert(all[i][1][1] == i) end");
    }),
      0
    ) << first;
    EXPECT_EQ(Stats().failures, 0);
    EXPECT_GT(Stats().checked, 40);
  }

  // A large collection that comes before everything went back keeps what is left for the next large ones; it goes back
  // when again none of the next collections needs it.
  TEST_F(
    LuaGcUpdate,
    ALargeCollectionStopsTheMemoryFromGoingBack
  )
  {
    int met = 0; // turns whose memory was still going back when the large one came
    EXPECT_EQ(
      Compared([this, &met](LuaState& state) {
      const auto waitFor = [](const auto& happens) {
        const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(20);
        while (!happens() && std::chrono::steady_clock::now() < end) {
          std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
      };
      const char* const large = "do local some = {} for i = 1, 80000 do some[i] = { i } end end collectgarbage()";
      Run(state, kProgram);
      Run(state, "all = {} for i = 1, 20000 do all[i] = { { i } } end for i = 1, 3 do collectgarbage() end");
      moho::lua_GcCheck = false; // it would wait for the thread
      for (int turn = 0; turn < 6; ++turn) {
        Run(state, large);
        const long before = Stats().giveBacks;
        const std::size_t all = Stats().scratch;
        moho::gLuaGcUpdateHoldGiveBackUs = 200000;
        Run(state, "for i = 1, 8 do collectgarbage() end");
        if (turn % 2 != 0) {
          waitFor([&] {
            return Stats().scratch < all * 3u / 4u;
          });
        }
        Run(state, large);
        const std::size_t left = Stats().scratch;
        moho::gLuaGcUpdateHoldGiveBackUs = 0;
        const bool stopped = Stats().giveBacks == before;
        const long wanted = before + (stopped ? 1 : 2); // it had ended already: the second large one's comes too
        if (stopped) {
          ++met;
          for (int i = 0; i < 5; ++i) {
            Run(state, "collectgarbage()");
            std::this_thread::sleep_for(std::chrono::milliseconds(20)); // enough for all of it
          }
          EXPECT_EQ(Stats().giveBacks, before);
          EXPECT_GE(Stats().scratch, left);
        }
        Run(state, "for i = 1, 8 do collectgarbage() end");
        CollectUntilGivenBack(state, wanted);
        EXPECT_EQ(Stats().giveBacks, wanted);
      }
      Run(state, "for i = 1, 20000 do assert(all[i][1][1] == i) end");
    }),
      0
    ) << first;
    EXPECT_EQ(Stats().failures, 0);
    EXPECT_GE(met, 3);
  }

  // The next collection, the end of the heap, another heap's collections and the switch, each while the thread gives a
  // large collection's scratch memory back.
  // ThreadSanitizer alone sees a hand-over without the wait: a plain build passes with it.
  TEST_F(
    LuaGcUpdate,
    TheScratchMemoryGoesBackWhileOthersWantIt
  )
  {
    std::array<int, 4> met{}; // turns of each kind whose memory was still going back when the other one came
    const auto enough = [&met](const int turns) { // a busy machine misses many
      return std::ranges::min(met) > 0 && std::accumulate(met.begin(), met.end(), 0) >= turns;
    };
    EXPECT_EQ(
      Compared([this, &met, &enough](LuaState& state) {
      Run(state, kProgram);
      Run(state, "all = {} for i = 1, 20000 do all[i] = { { i } } end");
      const char* const large = "do local some = {} for i = 1, 80000 do some[i] = { i } end end collectgarbage()";
      for (int turn = 0; turn < 64 || (turn < 128 && !enough(16)); ++turn) {
        moho::lua_GcCheck = false; // it would wait for the thread
        std::unique_ptr<LuaState> closes;
        if (turn % 4 == 1) {
          closes = std::make_unique<LuaState>(LuaState::LIB_BASE);
          Run(*closes, "all = {} for i = 1, 60000 do all[i] = { { i } } end"); // the larger heap
        }
        LuaState& heap = closes != nullptr ? *closes : state;
        Run(heap, "for i = 1, 3 do collectgarbage() end");
        Run(heap, large);
        const long start = Stats().collections;
        const long before = Stats().giveBacks;
        moho::gLuaGcUpdateHoldGiveBackUs = 2000;
        for (int i = 0; i < 20 && Stats().collections < start + 8; ++i) {
          moho::gLuaGcUpdateHoldUs = i >= 7 ? turn / 4 % 4 * 60 : 0;
          Run(heap, "collectgarbage()");
        }
        const std::size_t scratch = Stats().scratch;
        const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(50);
        while (Stats().scratch >= scratch && std::chrono::steady_clock::now() < end) {} // now it is at the next piece
        const int kind = turn % 4;
        met[static_cast<std::size_t>(kind)] += Stats().scratch < scratch && Stats().giveBacks == before ? 1 : 0;
        switch (kind) {
        case 0:
          Run(state, "collectgarbage()");
          break;
        case 1:
          closes.reset();
          break;
        case 2: {
          LuaState small(LuaState::LIB_BASE);
          Run(small, "some = { {} } for i = 1, 3 do collectgarbage() end");
          break;
        }
        default:
          moho::lua_GcUpdate = false;
          Run(state, "round(50)");
          moho::lua_GcUpdate = true;
        }
        moho::gLuaGcUpdateHoldUs = 0;
        moho::gLuaGcUpdateHoldGiveBackUs = 0;
        moho::lua_GcCheck = true;
        Run(state, "for i = 1, 4 do round(100) end");
        if (kind == 0) {
          CollectUntilGivenBack(state, before + 1); // the next large collection would call it off
          EXPECT_EQ(Stats().giveBacks, before + 1);
        }
        EXPECT_LE(Stats().giveBacks, before + 1);
      }
      Run(state, "for i = 1, 20000 do assert(all[i][1][1] == i) end");
    }),
      0
    ) << first;
    EXPECT_EQ(Stats().failures, 0);
    EXPECT_GE(Stats().giveBacks, 16); // the others were cut off
    EXPECT_TRUE(enough(8)) << "met " << testing::PrintToString(met);
    EXPECT_GT(Stats().checked, 100);
  }

  // The memory of a collection with many finalizers goes back while those of a later one still run.
  // ThreadSanitizer alone sees it when that takes a list the finalizers' loop reads: a plain build passes with it.
  TEST_F(
    LuaGcUpdate,
    TheScratchMemoryGoesBackWhileFinalizersRun
  )
  {
    int met = 0; // collections whose finalizers saw it go
    EXPECT_EQ(
      Compared([this, &met](LuaState& state) {
      const auto drop = [&state](const int count) {
        for (int id = 1; id <= count; ++id) {
          LuaObject userdata;
          static_cast<Counted*>(userdata.AssignNewUserData(&state, &CountedType::Instance()).mObj)->id = id;
        }
      };
      Run(state, "all = {} for i = 1, 300 do all[i] = { { i } } end for i = 1, 3 do collectgarbage() end");
      moho::lua_GcCheck = false; // it would wait for the thread
      for (int turn = 0; turn < 3; ++turn) {
        drop(20000);
        Run(state, "collectgarbage()");
        const long before = Stats().giveBacks;
        for (int i = 0; i < 12; ++i) {
          drop(200);
          sFinalized.clear();
          const long start = Stats().giveBacks;
          sOnFinalize = [&](const int id) {
            const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(id == 100 ? 100 : 0);
            do {
              std::this_thread::sleep_for(std::chrono::microseconds(50));
            } while (Stats().giveBacks == before && std::chrono::steady_clock::now() < end);
          };
          Run(state, "collectgarbage()");
          sOnFinalize = nullptr;
          EXPECT_EQ(sFinalized.size(), 200u);
          met += Stats().giveBacks != start ? 1 : 0;
        }
        CollectUntilGivenBack(state, before + 1);
        EXPECT_EQ(Stats().giveBacks, before + 1);
      }
      Run(state, "for i = 1, 300 do assert(all[i][1][1] == i) end");
    }),
      0
    ) << first;
    EXPECT_EQ(Stats().failures, 0);
    EXPECT_GE(met, 2);
  }

  // The memory beside the heap goes with the heap and with the switch, whatever the thread that frees it is doing, and
  // the next heap or the switch brings it back.
  TEST_F(
    LuaGcUpdate,
    ItsMemoryGoesWithTheHeapAndTheSwitch
  )
  {
    const auto game = [](LuaState& state) {
      Run(state, kProgram);
      Run(state, "all = {} for i = 1, 60000 do all[i] = { { i } } end for i = 1, 4 do round(200) end");
      EXPECT_GT(moho::LuaGcUpdateGetStats().memory, 0u);
      std::thread([&state] { // reported as written, and no collection of this heap takes it back
        Run(state, "for i = 1, 60000, 7 do all[i][1] = { i } end");
      })
        .join();
    };
    for (int i = 0; i < 3; ++i) {
      EXPECT_EQ(Compared(game), 0) << first;
      EXPECT_TRUE(MemoryIsGone());
    }
    EXPECT_EQ(
      Compared([&](LuaState& state) {
      for (int i = 0; i < 6; ++i) {
        game(state);
        moho::lua_GcUpdate = false;
        Run(state, "round(200)");
        EXPECT_TRUE(i % 2 != 0 || MemoryIsGone()); // or it is wanted again before it is gone
        Run(state, "round(200)");
        moho::lua_GcUpdate = true;
      }
      for (int i = 0; i < 20; ++i) { // closed while the thread is at the work a collection left
        LuaState second(LuaState::LIB_BASE);
        Run(second, kProgram);
        Run(second, "for i = 1, 3 do round(400) end");
      }
      EXPECT_TRUE(MemoryIsGone());
      Run(state, "for i = 1, 60000 do assert(all[i][1][1] == i) end round(200)");
    }),
      0
    ) << first;
    EXPECT_EQ(Stats().failures, 0);
    EXPECT_TRUE(MemoryIsGone());
  }

  // A state that closes while the side tables are being made ready for it.
  TEST_F(
    LuaGcUpdate,
    AShortLivedStateLeavesNoMemory
  )
  {
    EXPECT_EQ(
      Compared([](LuaState& state) {
      Run(state, "collectgarbage()");
      EXPECT_GT(moho::LuaGcUpdateGetStats().memory, 0u);
    }),
      0
    ) << first;
    EXPECT_TRUE(MemoryIsGone());
  }

  // Script errors that leave a function, a coroutine and a collection's caller half way.
  TEST_F(
    LuaGcUpdate,
    ScriptErrorsAroundACollection
  )
  {
    EXPECT_EQ(
      Compared([](LuaState& state) {
      Run(state, kProgram);
      Run(state, R"(
        round(300) round(300)
        local function fails(depth)
          local mine = { slots[depth] }
          if depth > 0 then fails(depth - 1) end
          round(60)
          error({ mine, 'left behind' })
        end
        for r = 1, 25 do
          local ok, message = pcall(fails, math.mod(r, 7))
          assert(not ok)
          slots[r] = { failed = message }
          local co = coroutine.create(function() round(40) local held = { {} } fails(3) end)
          assert(not coroutine.resume(co))
          threads[r] = co
          round(80)
        end
      )");
    }),
      0
    ) << first;
    EXPECT_EQ(Stats().fullMarks, 1);
    EXPECT_EQ(Stats().failures, 0);
  }

  // A host's own allocator may hand out blocks outside the Lua range, where the side tables have no place for them.
  ReallocFunction sShippedRealloc = nullptr;

  void* HostRealloc(
    void* const block,
    const int oldBytes,
    const int newBytes,
    void* const data,
    const char* const name,
    const unsigned int flags
  )
  {
    return sShippedRealloc(block, oldBytes, newBytes, data, name, flags);
  }

  TEST_F(
    LuaGcUpdate,
    WithAHostsAllocatorTheShippedMarkRuns
  )
  {
    long during = 0;
    EXPECT_EQ(
      Compared([&](LuaState& state) {
      Run(state, kProgram);
      Run(state, "for i = 1, 5 do round(300) end");
      global_State* const shared = state.GetCState()->l_G;
      sShippedRealloc = shared->reallocFunc;
      shared->reallocFunc = &HostRealloc;
      const long before = moho::LuaGcUpdateGetStats().collections;
      Run(state, "for i = 1, 5 do round(300) end");
      during = moho::LuaGcUpdateGetStats().collections - before;
      shared->reallocFunc = sShippedRealloc;
      Run(state, "for i = 1, 5 do round(300) end");
    }),
      0
    ) << first;
    EXPECT_EQ(during, 0);
    EXPECT_GE(Stats().collections, 10);
    EXPECT_EQ(Stats().fullMarks, 2); // the first of each stretch
  }

  // Objects made on another thread while the sim waits are missing from the sim's log of new ones.
  TEST_F(
    LuaGcUpdate,
    ObjectsLinkedOnAnotherThreadAreFound
  )
  {
    EXPECT_EQ(
      Compared([](LuaState& state) {
      Run(state, kProgram);
      Run(state, "for i = 1, 5 do round(300) end");
      for (int i = 0; i < 10; ++i) {
        std::thread other([&] {
          Run(
            state, "for i = 1, 50 do slots[i] = { {}, 'other' .. i } threads[i] = coroutine.create(function() end) end"
          );
        });
        other.join();
        Run(state, "round(50)");
      }
    }),
      0
    ) << first;
  }

  // Another thread collects the sim's heap while the sim waits: the shipped way, so what it frees is unknown to what is
  // kept, and new objects come to those addresses. The thread between two collections waits, or is in the middle of its
  // work.
  TEST_F(
    LuaGcUpdate,
    ACollectionOnAnotherThread
  )
  {
    std::vector<int> heap[2];
    for (int update = 0; update < 2; ++update) {
      moho::lua_GcUpdate = update != 0;
      sFinalized.clear();
      const int differences = Compared([&](LuaState& state) {
        const auto note = [&] {
          heap[update].push_back(static_cast<int>(state.GetCState()->l_G->nblocks));
          heap[update].push_back(static_cast<int>(sFinalized.size()));
        };
        Run(state, kSizedProgram);
        Run(state, "big = {} for i = 1, 60000 do big[i] = { { i }, 'big' .. i } end for i = 1, 5 do round(300) end");
        for (int turn = 1; turn <= 40; ++turn) {
          moho::gLuaGcUpdateHoldUs = turn % 4 == 0 ? 3000 : 0;
          const std::string at = std::to_string(turn);
          LuaObject userdata;
          const scfa::RRef ref = userdata.AssignNewUserData(&state, &CountedType::Instance());
          static_cast<Counted*>(ref.mObj)->id = turn;
          state.GetGlobals().SetObject(("counted" + std::to_string(turn % 3)).c_str(), userdata);
          userdata = LuaObject();
          // Many lists go, so that the thread between two collections has much to tidy.
          Run(state, "for i = " + at + ", 60000, 3 do big[i] = nil end round(50)");
          note();
          std::thread([&] {
            Run(state, "for i = " + at + ", 400, 5 do slots[i] = nil threads[i] = nil end collectgarbage()");
            if (turn % 2 == 0) {
              Run(state, "for i = " + at + ", 400, 7 do slots[i] = { {}, 'other' .. i } end collectgarbage()");
            }
          }).join();
          note();
          if (turn % 5 != 0) { // else nothing new until the next collection
            Run(state, "for i = " + at + ", 60000, 3 do big[i] = { { i }, 'new' .. i } end");
            Run(state, "for i = " + at + ", 400, 9 do threads[i] = coroutine.create(function() end) end");
          }
          Run(state, "collectgarbage()");
          note();
          Run(state, "for i = " + at + ", 60000, 3 do if big[i] then assert(big[i][1][1] == i) end end round(50)");
          note();
        }
        heap[update].insert(heap[update].end(), sFinalized.begin(), sFinalized.end());
      });
      EXPECT_EQ(differences, 0) << first;
    }
    EXPECT_TRUE(Same(heap[0], heap[1]));
    EXPECT_GE(Stats().fullMarks, 40); // one after each
    EXPECT_GE(Stats().collections, 2 * Stats().fullMarks);
    EXPECT_EQ(Stats().failures, 0);
  }

  // The sim moves to another thread and back: neither one's log of new objects has what the other made.
  TEST_F(
    LuaGcUpdate,
    TheSimsThreadChanges
  )
  {
    EXPECT_EQ(
      Compared([](LuaState& state) {
      constexpr const char* kNew =
        "for i = 1, 40 do slots[i] = { {}, 'new' .. i } threads[i] = coroutine.create(function() end) end";
      Run(state, kProgram);
      Run(state, "for i = 1, 5 do round(300) end");
      for (int turn = 0; turn < 20; ++turn) {
        Run(state, kNew);
        std::thread([&] {
          moho::tIsSimThread = true;
          Run(state, turn % 2 == 0 ? "round(40)" : "collectgarbage()");
          Run(state, kNew);
        }).join();
        if (turn % 3 != 0) {
          Run(state, kNew);
        }
        Run(state, "collectgarbage() round(40)");
      }
    }),
      0
    ) << first;
    EXPECT_GE(Stats().fullMarks, 40);
    EXPECT_EQ(Stats().failures, 0);
  }

  // The sim moves to another thread and stays there, and the first one still makes objects between two collections:
  // the log of the sim's new thread lacks them, and the first thread's is no longer the one in use.
  TEST_F(
    LuaGcUpdate,
    TheSimsFormerThreadStillMakesObjects
  )
  {
    EXPECT_EQ(
      Compared([](LuaState& state) {
      Run(state, kProgram);
      Run(state, "for i = 1, 5 do round(300) end");
      std::binary_semaphore formers{0};
      std::binary_semaphore sims{1};
      constexpr int kTurns = 20;
      std::thread sim([&] {
        moho::tIsSimThread = true;
        for (int turn = 0; turn < kTurns; ++turn) {
          sims.acquire();
          const std::string at = std::to_string(turn); // the newest object of each list is one the sim knows about
          Run(state, "slots[1] = { 'sims" + at + "' } threads[1] = coroutine.create(function() end) collectgarbage()");
          formers.release();
        }
      });
      for (int turn = 0; turn < kTurns; ++turn) {
        formers.acquire();
        const std::string at = std::to_string(turn);
        Run(state, "for i = 2, 40 do slots[i] = { {}, 'formers" + at + "_' .. i } end");
        Run(state, "for i = 2, 40 do threads[i] = coroutine.create(function() end) end");
        sims.release();
      }
      sim.join();
      Run(state, "for i = 2, 40 do assert(slots[i][2] == 'formers" + std::to_string(kTurns - 1) + "_' .. i) end");
    }),
      0
    ) << first;
    EXPECT_EQ(Stats().failures, 0);
    EXPECT_LE(Stats().fullMarks, 3); // else the logs are not what the collections go by
  }

  /** Workers for collections off the sim's thread, as the interface has them; `sOn` turns them on. */
  struct OtherWorkers
  {
    static inline bool sOn = false;

    OtherWorkers()
    {
      moho::RegisterUserGcDispatcher(
        {[](
           const std::size_t count, const std::size_t grain, void (*fn)(void*, std::size_t, std::size_t), void* context
         ) {
        std::vector<std::thread> threads;
        for (std::size_t begin = 0; begin < count; begin += grain) {
          threads.emplace_back(fn, context, begin, std::min(count, begin + grain));
        }
        for (std::thread& thread : threads) {
          thread.join();
        }
      },
         []() {
        return 2u;
      },
         &sOn,
         &sOn}
      );
    }

    ~OtherWorkers()
    {
      moho::RegisterUserGcDispatcher({});
      sOn = false;
    }
  };

  // The other thread has workers as well, as the interface's has: its sweep leaves places to split the lists at, and
  // the sim's older ones name what it freed.
  TEST_F(
    LuaGcUpdate,
    AnotherThreadCollectsWithItsOwnWorkers
  )
  {
    const OtherWorkers workers;
    std::vector<int> heap[3];
    for (int way = 0; way < 3; ++way) { // the plain collector there, the parallel one, and the sim's updates
      OtherWorkers::sOn = way != 0;
      moho::lua_GcUpdate = way == 2;
      const int differences = Compared([&](LuaState& state) {
        Run(state, kSizedProgram);
        Run(state, "many = {} for i = 1, 60000 do many[i] = { i } end for i = 1, 4 do round(300) end");
        for (int turn = 1; turn <= 24; ++turn) {
          const std::string each = "for i = " + std::to_string(turn) + ", 60000, " + std::to_string(turn % 5 + 2);
          std::thread([&] {
            Run(state, each + " do many[i] = nil end collectgarbage()");
            if (turn % 3 == 0) {
              Run(state, each + " do many[i] = { 'other' .. i } end collectgarbage()");
            }
          }).join();
          if (turn % 4 != 0) {
            Run(state, each + " do many[i] = { 'new' .. i } end");
          }
          Run(state, "collectgarbage()");
          heap[way].push_back(static_cast<int>(state.GetCState()->l_G->nblocks));
          Run(state, each + " do many[i] = { i } end round(50)");
          heap[way].push_back(static_cast<int>(state.GetCState()->l_G->nblocks));
          Run(state, "for i = 1, 60000 do assert(many[i] == nil or type(many[i][1]) ~= 'nil') end");
        }
      });
      EXPECT_EQ(differences, 0) << first;
    }
    EXPECT_TRUE(Same(heap[0], heap[1]));
    EXPECT_TRUE(Same(heap[0], heap[2]));
  }

  // Two heaps, as the rules' and the sim's: the sim has collected both, then another thread writes and collects the
  // first one while the sim collects its own, over and over. Then the sim gets the first one back.
  TEST_F(
    LuaGcUpdate,
    AHeapTheSimCollectedIsCollectedBesideIt
  )
  {
    const OtherWorkers workers;
    std::vector<int> heap[3];
    for (int way = 0; way < 3; ++way) { // the plain collector, the parallel one that updates, the serial one's lists
      moho::sim_Workers = way == 1 ? 3 : 0;
      moho::lua_GcSideMarks = way != 0;
      OtherWorkers::sOn = way == 1;
      const int differences = Compared([&](LuaState& state) {
        constexpr const char* kMany = "many = {} for i = 1, 30000 do many[i] = { {} } end round(200)";
        Run(state, kSizedProgram);
        Run(state, kMany);
        const auto play = [](LuaState& played, const int turns, std::vector<int>& bytes) {
          for (int turn = 1; turn <= turns; ++turn) {
            const std::string each = "for i = " + std::to_string(turn) + ", 30000, " + std::to_string(turn % 5 + 3);
            Run(played, each + " do many[i] = { { i }, 'new' .. i } end round(60)");
            Run(played, each + " do assert(many[i][1][1] == i) many[i] = {} end");
            bytes.push_back(static_cast<int>(played.GetCState()->l_G->nblocks));
          }
        };
        for (int games = 0; games < 6; ++games) {
          LuaState rules(LuaState::LIB_BASE);
          Run(rules, kSizedProgram);
          Run(rules, kMany);
          for (int i = 0; i < games % 3; ++i) { // with the one in kMany: once, twice, three times in a row
            Run(rules, "round(20)");
          }
          std::vector<int> bytes;
          std::atomic<bool> filled{false};
          std::thread other([&] { // first only new objects, for as long as the sim takes for some collections
            Run(rules, "collectgarbage(1000000)");
            for (int i = 0; i < 2000 && !filled.load(); ++i) {
              Run(rules, "for i = 1, 500 do local t = {} end");
            }
            Run(rules, "collectgarbage()");
            play(rules, 20, bytes);
          });
          play(state, 3, heap[way]);
          filled.store(true);
          play(state, 17, heap[way]);
          other.join();
          play(rules, 3, bytes);
          play(state, 1, heap[way]);
          heap[way].insert(heap[way].end(), bytes.begin(), bytes.end());
        }
      });
      EXPECT_EQ(differences, 0) << first;
    }
    EXPECT_TRUE(Same(heap[0], heap[1]));
    EXPECT_TRUE(Same(heap[0], heap[2]));
  }

  // Without workers a table names the buffer its list is in by a number that comes round again after 127 of them. Two
  // heaps have those numbers in common: a table of the one that was not collected meanwhile must not find the other's.
  TEST_F(
    LuaGcUpdate,
    AnotherHeapsListsAreNotTaken
  )
  {
    moho::sim_Workers = 0;
    moho::lua_GcSideMarks = true;
    EXPECT_EQ(
      Compared([](LuaState& state) {
      LuaState kept(LuaState::LIB_BASE);
      LuaState small(LuaState::LIB_BASE);
      Run(small, "collectgarbage()");
      // Lists of one entry each, so that every other place in the other heap's buffer is the start of one.
      Run(kept, "for i = 1, 3000 do held = { held or {}, math.mod(i, 3) == 0 and {} or nil } end collectgarbage()");
      Run(state, "for i = 1, 30000 do chain = { chain or {} } end collectgarbage()");
      for (int buffer = 0; buffer < 127; ++buffer) {
        std::thread([&] {
          Run(small, "collectgarbage()"); // makes the sim's next collection start another buffer
        }).join();
        Run(state, "collectgarbage()");
      }
      Run(kept, "collectgarbage() for i = 1, 100 do local t = {} end");
      Run(kept, "local t, n = held, 0 while t[1] do t = t[1] n = n + 1 end assert(n == 3000) collectgarbage()");
    }),
      0
    ) << first;
  }

  // Functions that use locals of coroutines dropped while they wait: the local and its value stay for them, whatever
  // the value is, and go with the last of them. What no function uses goes with its coroutine.
  constexpr const char* kDropped = R"(
    kept, seen = {}, {}
    local function weakKeys() return setmetatable({}, { __mode = 'k' }) end
    local function drop(body) coroutine.resume(coroutine.create(body)) end
    local function chain(name, n, order) -- each holds the function that uses the next one's local
      local use, body = {}, {}
      for k = 1, 3 do
        local i = k -- the functions would share k
        body[i] = function()
          local held = use[i - 1] or { n }
          use[i] = function() return i == 1 and held[1] or held() end
          coroutine.yield()
        end
      end
      local threads = {}
      for i = 1, 3 do threads[order[i]] = coroutine.create(body[order[i]]) end
      for i = 1, 3 do coroutine.resume(threads[i]) end
      kept[name] = use[3]
    end
    function make(n)
      kept, seen = {}, { used = weakKeys(), unused = weakKeys(), late = weakKeys(), finalized = weakKeys() }
      drop(function()
        local t, s, f, v = { n, { n } }, 'text ' .. n, function() return { n } end, n
        seen.used[t] = true
        kept.table = function() return t[1] + t[2][1] end
        kept.set = function(new) t = new end
        kept.string = function() return s end
        kept.called = function() return f()[1] end
        kept.add = function() v = v + 1 end
        kept.number = function() return v end
        coroutine.yield()
      end)
      drop(function()
        local t = { n }
        seen.unused[t] = true
        local function own() return t end
        coroutine.yield()
      end)
      drop(function()
        local u = counted
        counted = nil
        kept.userdata = function() return u end
        coroutine.yield()
      end)
      drop(function() -- only the metatable of a userdata that nobody holds has the function
        local t = { n }
        seen.finalized[t] = true
        last.use = function() return t end
        last = nil
        coroutine.yield()
      end)
      chain('up', n, { 1, 2, 3 })
      chain('down', n, { 3, 2, 1 })
      waiting = coroutine.create(function()
        local t = { n }
        seen.late[t] = true
        lateUse = function() return t end
        coroutine.yield()
      end)
      coroutine.resume(waiting)
    end
    local function churn() for i = 1, 300 do local t = { { i }, 'some ' .. i, function() return i end } end end
    function check(n, first)
      churn()
      assert(kept.string() == 'text ' .. n)
      assert(kept.called() == n and kept.up() == n and kept.down() == n)
      assert(kept.userdata())
      assert(next(seen.unused) == nil)
      if first then
        assert(kept.table() == 2 * n and next(seen.used)[1] == n)
        assert(next(seen.finalized)[1] == n) -- its finalizer has run just now
        kept.set({ n + 1, { n + 2 } })
        assert(next(seen.late)[1] == n and lateUse()[1] == n)
        lateUse = nil -- the function goes first, then the coroutine: nothing may remember it
      else
        assert(kept.table() == 2 * n + 3 and next(seen.used) == nil)
        assert(next(seen.finalized) == nil)
        assert(next(seen.late)[1] == n)
        waiting = nil
      end
      kept.add()
      assert(kept.number() == n + (first and 1 or 2))
      churn()
    end
  )";

  /// Plays kDropped, `heap` gets its size after every collection.
  void PlayDropped(
    LuaState& state,
    std::vector<int>& heap
  )
  {
    const auto run = [&state](const std::string& source) {
      lua_State* const lua = state.GetCState();
      ASSERT_EQ(luaL_loadbuffer(lua, source.c_str(), source.size(), "=test"), 0) << lua_tostring(lua, -1);
      ASSERT_EQ(LuaCallProtected(lua, 0, 0), 0) << lua_tostring(lua, -1);
    };
    const auto collect = [&] {
      run("collectgarbage()");
      heap.push_back(static_cast<int>(state.GetCState()->l_G->nblocks));
      run("collectgarbage(1000000)"); // none on the way
    };
    const auto finalized = [](const int id) {
      return std::ranges::count(sFinalized, id);
    };
    sFinalized.clear();
    run(kDropped);
    collect();
    for (int turn = 1; turn <= 40 && !testing::Test::HasFatalFailure(); ++turn) {
      const std::string n = std::to_string(turn);
      {
        LuaObject counted;
        static_cast<Counted*>(counted.AssignNewUserData(&state, &CountedType::Instance()).mObj)->id = turn;
        state.GetGlobals().SetObject("counted", counted);
        LuaObject dropped;
        static_cast<Counted*>(dropped.AssignNewUserData(&state, &CountedType::Instance()).mObj)->id = -turn;
        LuaObject metatable;
        metatable.AssignNewTable(&state, 0, 0);
        dropped.SetMetaTable(metatable);
        state.GetGlobals().SetObject("last", metatable);
      }
      run("make(" + n + ")");
      if (turn == 40) {
        break; // the closing state finds them all
      }
      collect();
      EXPECT_EQ(finalized(-turn), 1);
      run("check(" + n + ", true)");
      collect();
      run("check(" + n + ", false)");
      collect();
      run("assert(next(seen.late) == nil)");
      if (turn % 3 != 0) {
        run("kept = {}");
        EXPECT_EQ(finalized(turn), 0);
        collect();
        EXPECT_EQ(finalized(turn), 1);
      } // else they go together with the next turn's coroutines
    }
  }

  // Functions that use locals of coroutines, and through them other functions: some coroutines are dropped at once,
  // some later, some run to their end. `sum` goes over what the functions still find.
  constexpr const char* kDroppedAtRandom = R"(
    local seed = 4321
    local function rnd(n) seed = math.mod(seed * 1103 + 12289, 1048573) return math.mod(seed, n) + 1 end
    functions, threads, sum = {}, {}, 0
    for i = 1, 60 do functions[i] = 0 end
    for i = 1, 20 do threads[i] = false end
    local function value(of, depth) if type(of) == 'function' then return of(depth) end return of end
    local function start(a, b, slot)
      local thread = coroutine.create(function()
        local one, two = functions[a], { functions[b], 'text ' .. a }
        functions[slot] = function(depth, new)
          if depth == 0 then return slot end
          if new then two = { new, 'new' } end
          return math.mod(value(one, depth - 1) * 31 + value(two[1], depth - 1) + string.len(two[2]), 1000003)
        end
        coroutine.yield()
        one = b
      end)
      coroutine.resume(thread)
      return thread
    end
    function step(n)
      for i = 1, n do
        local what = rnd(8)
        if what <= 3 then start(rnd(60), rnd(60), rnd(60))
        elseif what <= 5 then threads[rnd(20)] = start(rnd(60), rnd(60), rnd(60))
        elseif what == 6 then local at = rnd(20) if threads[at] then coroutine.resume(threads[at]) end
        elseif what == 7 then local f = functions[rnd(60)] if f ~= 0 then f(1, rnd(1000)) end
        else functions[rnd(60)] = 0 end
      end
      collectgarbage()
      for i = 1, 60 do sum = math.mod(sum * 7 + value(functions[i], 4), 1000003) end
    end
  )";

  /// The collectors a sim has.
  struct SCollector
  {
    const char* name;
    int workers;
    bool sideMarks;
    bool update;
  };
  constexpr SCollector kCollectors[] = {
    {"header marks", 0, false, false},
    {"side marks", 0, true, false},
    {"parallel mark", 3, true, false},
    {"updated marks", 3, true, true}
  };

  struct LuaGcDroppedCoroutines : LuaGcUpdate
  {
    void SetUp() override
    { // on 32-bit as well
      moho::lua_GcCheck = true;
      moho::lua_GcUpdate = true;
    }
  };

  TEST_F(
    LuaGcDroppedCoroutines,
    TheirLocalsStayForTheFunctionsThatUseThem
  )
  {
    EXPECT_EQ(
      Compared([](LuaState& state) {
      Run(
        state,
        "coroutine.resume(coroutine.create(function() local t = {} own = function() return t end own = nil "
        "coroutine.yield() end)) collectgarbage() collectgarbage()"
      );
    }),
      0
    ) << first;
    EXPECT_EQ(outliving, 0) << "no function was left to use it";
    std::vector<int> plain;
    int lines = 0; // the check writes 200 at most
    for (const SCollector& way : kCollectors) {
      SCOPED_TRACE(way.name);
      moho::sim_Workers = way.workers;
      moho::lua_GcWorkers = 0;
      moho::lua_GcSideMarks = way.sideMarks;
      moho::lua_GcUpdate = way.update;
      for (const bool check : {true, false}) {
        moho::lua_GcCheck = check;
        std::vector<int> heap;
        EXPECT_EQ(
          Compared([&heap](LuaState& state) {
          PlayDropped(state, heap);
        }),
          0
        ) << first;
        EXPECT_GT(heap.size(), 140u);
        lines += outliving;
        plain = plain.empty() ? heap : plain;
        EXPECT_TRUE(Same(plain, heap));
      }
    }
    EXPECT_GT(lines, 100);
  }

  TEST_F(
    LuaGcDroppedCoroutines,
    TheirLocalsStayInARandomProgram
  )
  {
    moho::lua_GcWorkers = 0;
    std::vector<int> plain;
    for (const SCollector& way : kCollectors) {
      SCOPED_TRACE(way.name);
      moho::sim_Workers = way.workers;
      moho::lua_GcSideMarks = way.sideMarks;
      moho::lua_GcUpdate = way.update;
      std::vector<int> found;
      EXPECT_EQ(
        Compared([&found](LuaState& state) {
        Run(state, kDroppedAtRandom);
        for (int turn = 0; turn < 600; ++turn) {
          Run(state, "step(" + std::to_string(turn % 7 * 5 + 1) + ")");
          found.push_back(static_cast<int>(state.GetCState()->l_G->nblocks));
          found.push_back(static_cast<int>(state.GetGlobal("sum").GetNumber()));
        }
      }),
        0
      ) << first;
      plain = plain.empty() ? found : plain;
      EXPECT_TRUE(Same(plain, found));
    }
  }

  // Several coroutines dropped at once, some older than the last collections and some new: their locals, numbers here,
  // come to the heap's object list in the order the shipped mark gives. Later frees go in that order.
  TEST_F(
    LuaGcDroppedCoroutines,
    TheirLocalsAreListedInOneOrder
  )
  {
    moho::lua_GcWorkers = 0;
    std::vector<int> plain;
    for (const SCollector& way : kCollectors) {
      SCOPED_TRACE(way.name);
      moho::sim_Workers = way.workers;
      moho::lua_GcSideMarks = way.sideMarks;
      moho::lua_GcUpdate = way.update;
      for (const bool check : {true, false}) {
        moho::lua_GcCheck = check;
        std::vector<int> listed;
        EXPECT_EQ(
          Compared([&listed](LuaState& state) {
          Run(state, R"(
            threads, functions, made = {}, {}, 0
            function start(name)
              local thread = coroutine.create(function()
                made = made + 3
                local a, b, unused = made, made + 1, -made
                local function own() return unused end
                functions[name] = function() a = a + 0 return b end
                coroutine.yield()
              end)
              coroutine.resume(thread)
              threads[name] = thread
            end
          )");
          for (int turn = 0; turn < 12; ++turn) {
            Run(state, "for i = 1, 9 do start('old' .. i) end collectgarbage()");
            Run(state, "for i = 10, 14 do start('old' .. i) end collectgarbage() collectgarbage()");
            Run(state, "coroutine.resume(threads.old3) threads.old3 = nil threads.old7 = nil functions.old7 = nil");
            Run(state, "collectgarbage()"); // holes among the old ones
            Run(state, "for i = 1, 6 do start('new' .. i) end threads = { threads.old5, threads.new2 }");
            Run(state, "collectgarbage()");
            for (const GCObject* object = state.GetCState()->l_G->rootgc; object != nullptr;
                 object = object->gch.next) {
              if (object->gch.tt == LUA_TUPVALUE && object->uv.value.tt == LUA_TNUMBER) {
                listed.push_back(static_cast<int>(object->uv.value.value.n));
              }
            }
            Run(state, "threads = {} collectgarbage() functions = {}");
          }
        }),
          0
        ) << first;
        EXPECT_GT(listed.size(), 12u * 30u);
        plain = plain.empty() ? listed : plain;
        EXPECT_TRUE(Same(plain, listed));
      }
    }
  }

  // Thousands of coroutines dropped at once, which the collector's threads free: never resumed, waiting (these have a
  // wrapper), ended, with a stack that grew, with locals that functions still use, and with ones nobody uses. The same
  // bytes counted, thresholds, coroutines and objects in the same order as the shipped sweep leaves them.
  TEST_F(
    LuaGcDroppedCoroutines,
    ThousandsAreFreedTogetherAsOneByOne
  )
  {
    std::vector<int> plain;
    for (const SCollector& way : kCollectors) {
      for (const int collectors : {0, 8}) {
        SCOPED_TRACE(way.name);
        moho::sim_Workers = way.workers;
        moho::lua_GcWorkers = collectors;
        moho::lua_GcSideMarks = way.sideMarks;
        moho::lua_GcUpdate = way.update;
        std::vector<int> heap;
        EXPECT_EQ(
          Compared([&heap](LuaState& state) {
          Run(state, R"(
            threads, functions, made = {}, {}, 0
            local function deep(n) if n > 0 then return 1 + deep(n - 1) end coroutine.yield() return 0 end
            function start(name)
              made = made + 1
              local id, kind = made, math.mod(made, 7)
              local thread = coroutine.create(function()
                local mine, unused = id, -id
                if kind == 1 then functions[math.mod(id, 900)] = function() mine = mine + 0 return mine end end
                if kind == 2 then local function own() return unused end own() end
                if kind == 3 then deep(60) end
                if kind ~= 4 then coroutine.yield() end
              end)
              if kind ~= 0 then coroutine.resume(thread) end
              threads[name] = thread
            end
          )");
          const global_State* const g = state.GetCState()->l_G;
          const auto note = [&heap, g] {
            heap.push_back(static_cast<int>(g->nblocks));
            heap.push_back(static_cast<int>(g->GCthreshold));
            int threads = 0;
            for (const GCObject* object = g->rootgc1; object != nullptr; object = object->gch.next) {
              threads = threads * 31 % 1000003 + object->th.stacksize + object->th.size_ci;
            }
            heap.push_back(threads);
            int locals = 0;
            for (const GCObject* object = g->rootgc; object != nullptr; object = object->gch.next) {
              if (object->gch.tt == LUA_TUPVALUE && object->uv.value.tt == LUA_TNUMBER) {
                locals = (locals * 31 + static_cast<int>(object->uv.value.value.n) + 100000) % 1000003;
              }
            }
            heap.push_back(locals);
          };
          for (int turn = 0; turn < 6; ++turn) {
            Run(state, "for i = 1, 6000 do start(i) end collectgarbage()");
            note(); // those of the turn before went, all of them older than the last collection
            Run(state, "for i = 1, 6000 do if math.mod(i, 5) ~= 0 then threads[i] = nil end end collectgarbage()");
            note(); // holes among the old ones
            Run(state, "for i = 1, 3000 do start(i) start(i) end collectgarbage()");
            note(); // new ones among them
            Run(state, "for i = 1, 6000, 3 do if threads[i] then coroutine.resume(threads[i]) end end");
            Run(state, "threads = {}");
            // Named as the running one, a coroutine that goes gives this back to the main thread.
            state.GetCState()->l_G->lstate = lua_newthread(state.GetCState());
            lua_settop(state.GetCState(), -2);
            lua_setgcthreshold(state.GetCState(), 0);
            EXPECT_EQ(g->lstate, g->mainthread);
            note();
          }
          Run(state, "for i = 1, 3000 do start(i) end");
        }),
          0
        ) << first;
        plain = plain.empty() ? heap : plain;
        EXPECT_TRUE(Same(plain, heap));
      }
    }
  }

  // The threads of ForkThread: their wrapper belongs to the task, also when the thread goes first; a task that ended
  // has taken it along.
  TEST_F(
    LuaGcDroppedCoroutines,
    ATasksWrapperIsLeftToTheTask
  )
  {
    std::vector<int> plain;
    for (const SCollector& way : kCollectors) {
      for (const int collectors : {0, 8}) {
        SCOPED_TRACE(way.name);
        moho::sim_Workers = way.workers;
        moho::lua_GcWorkers = collectors;
        moho::lua_GcSideMarks = way.sideMarks;
        moho::lua_GcUpdate = way.update;
        std::vector<int> heap;
        EXPECT_EQ(
          Compared([&heap](LuaState& state) {
          Run(state, "collectgarbage()");
          for (int turn = 0; turn < 3; ++turn) {
            std::vector<LuaState*> running;
            std::vector<LuaState*> dropped;
            for (int index = 0; index < 3000; ++index) {
              auto* const wrapper = new LuaState(&state);
              wrapper->m_luaTask = reinterpret_cast<moho::CLuaTask*>(&heap); // only asked whether there is one
              if (index % 3 == 0) {
                delete wrapper; // its task ended
              } else if (index % 3 == 1) {
                wrapper->m_threadObj.Reset();
                dropped.push_back(wrapper);
              } else {
                running.push_back(wrapper);
              }
            }
            Run(state, "collectgarbage()");
            heap.push_back(static_cast<int>(state.GetCState()->l_G->nblocks));
            for (LuaState* const wrapper : dropped) {
              EXPECT_NE(wrapper->m_state, nullptr);
              wrapper->m_state = nullptr; // freed
              delete wrapper;
            }
            for (LuaState* const wrapper : running) {
              EXPECT_EQ(wrapper->m_state->stateUserData, wrapper);
              delete wrapper;
            }
            Run(state, "collectgarbage()");
            heap.push_back(static_cast<int>(state.GetCState()->l_G->nblocks));
          }
        }),
          0
        ) << first;
        plain = plain.empty() ? heap : plain;
        EXPECT_TRUE(Same(plain, heap));
      }
    }
  }

  // The incremental collector has Lua 5.1's rule, which asks once: here for chains and functions found late as well.
  TEST_F(
    LuaGcDroppedCoroutines,
    TheIncrementalCollectorKeepsThemToo
  )
  {
    LuaState state(LuaState::LIB_BASE, true);
    std::vector<int> heap;
    PlayDropped(state, heap);
  }

  // Sims one after the other in one process: each state is made on a helper thread, played on a sim thread of its own
  // and closed on a third one. Nothing of the one before may be taken for the next one's.
  TEST_F(
    LuaGcUpdate,
    SimsFollowEachOther
  )
  {
    CheckLog log;
    std::vector<int> heap[3];
    for (int way = 0; way < 3; ++way) { // the plain collector, the parallel one that updates, and both in turns
      moho::lua_GcSideMarks = way != 0;
      for (int sim = 0; sim < 8; ++sim) {
        moho::sim_Workers = way == 0 || (way == 2 && sim % 2 == 0) ? 0 : 3;
        std::unique_ptr<LuaState> state;
        std::thread([&] {
          state = std::make_unique<LuaState>(LuaState::LIB_BASE);
          Run(*state, kSizedProgram);
          Run(*state, "many = {} for i = 1, 20000 do many[i] = { {} } end round(200) round(200)");
        }).join();
        std::thread([&] {
          moho::tIsSimThread = true;
          for (int turn = 0; turn < 12; ++turn) {
            Run(
              *state,
              "for i = " + std::to_string(turn + 1) + ", 20000, 5 do many[i] = { {}, 'new' .. i } end round(100)"
            );
            heap[way].push_back(static_cast<int>(state->GetCState()->l_G->nblocks));
          }
        }).join();
        state.reset();
      }
    }
    EXPECT_EQ(log.differences, 0) << log.first;
    EXPECT_TRUE(Same(heap[0], heap[1]));
    EXPECT_TRUE(Same(heap[0], heap[2]));
  }

  // Without workers the sim's collections keep other things: which tables have nothing to mark, the last survivors, the
  // tables' lists. A collection on another thread, or on one that was the sim's before, makes them unknown as well.
  TEST_F(
    LuaGcUpdate,
    WithoutWorkersOtherThreadsCollect
  )
  {
    moho::sim_Workers = 0;
    for (const bool sim : {false, true}) {
      std::vector<int> heap[2];
      for (int kept = 0; kept < 2; ++kept) {
        moho::lua_GcSideMarks = kept != 0;
        const int differences = Compared([&](LuaState& state) {
          Run(state, kSizedProgram);
          Run(state, "many = {} for i = 1, 40000 do many[i] = {} end for i = 1, 4 do round(300) end");
          for (int turn = 1; turn <= 24; ++turn) {
            const std::string each = "for i = " + std::to_string(turn) + ", 40000, " + std::to_string(turn % 5 + 2);
            std::thread([&] {
              moho::tIsSimThread = sim;
              Run(state, each + " do many[i] = nil end collectgarbage()");
              if (turn % 3 == 0) { // new ones at the freed addresses already
                Run(state, each + " do many[i] = { { i }, 'other' .. i } end collectgarbage()");
              }
            }).join();
            Run(state, each + " do many[i] = { { i }, 'new' .. i } end collectgarbage()");
            heap[kept].push_back(static_cast<int>(state.GetCState()->l_G->nblocks));
            Run(state, each + " do assert(many[i][1][1] == i and many[i][2] == 'new' .. i) end round(50)");
            Run(state, each + " do many[i] = {} end round(50) round(50)");
            heap[kept].push_back(static_cast<int>(state.GetCState()->l_G->nblocks));
          }
        });
        EXPECT_EQ(differences, 0) << first;
      }
      EXPECT_TRUE(Same(heap[0], heap[1]));
    }
  }

  // The same, and the only trace of the collection between is in a table that was weak for its time: nobody wrote that
  // table, but its list names what is gone. Without workers in between, then with them and not updated.
  TEST_F(
    LuaGcUpdate,
    WithoutWorkersATableIsWeakForACollection
  )
  {
    moho::lua_GcUpdate = false;
    for (const bool other : {true, false}) {
      const int differences = Compared([&](LuaState& state) {
        moho::sim_Workers = 0;
        Run(state, "meta = {} held = setmetatable({}, meta) junk = {} collectgarbage(1000000)");
        for (int turn = 1; turn <= 10; ++turn) {
          Run(state, "for i = 1, 20000 do held[i] = { { i } } end collectgarbage() collectgarbage()");
          Run(state, "assert(held[1] and held[20000]) meta.__mode = 'v'");
          moho::sim_Workers = other ? 0 : 3;
          if (other) {
            std::thread([&] {
              Run(state, "collectgarbage()");
            }).join();
          } else {
            Run(state, "collectgarbage()");
          }
          moho::sim_Workers = 0;
          Run(state, "assert(held[1] == nil and held[20000] == nil) meta.__mode = nil collectgarbage(1000000)");
          Run(state, "for i = 1, 9000 do junk[i] = { i } end for i = 1, 9000, 2 do junk[i] = nil end collectgarbage()");
          Run(state, "for i = 2, 9000, 2 do assert(junk[i][1] == i) end junk = {} collectgarbage(1000000)");
        }
      });
      EXPECT_EQ(differences, 0) << first;
    }
  }

  // The same: the newest survivor goes on the other thread, and a new object takes its address with garbage behind it.
  // The survivors' copy would start there, and never come to the garbage.
  TEST_F(
    LuaGcUpdate,
    WithoutWorkersTheNewestSurvivorIsReplaced
  )
  {
    moho::sim_Workers = 0;
    for (const bool sideMarks : {false, true}) {
      moho::lua_GcSideMarks = sideMarks;
      int found = 0;
      const int differences = Compared([&](LuaState& state) {
        const auto call = [&](const char* const name) {
          lua_getglobal(state.GetCState(), name);
          ASSERT_EQ(LuaCallProtected(state.GetCState(), 0, 0), 0);
        };
        Run(state, R"(
          function make() -- a sweep frees the newest first, so the older ones' blocks are taken before that one's
            older = {} for i = 1, 500 do older[i] = {} end
            newest = {} collectgarbage()
          end
          function drop() newest = nil older = nil collectgarbage() collectgarbage(1000000) end
          function another() newest = {} end
          function collect() collectgarbage() end
        )");
        call("collect");
        for (int turn = 0; turn < 20; ++turn) {
          call("make");
          call("make");
          const void* const before = state.GetGlobal("newest").m_object.value.p;
          std::thread([&] {
            call("drop");
            bool again = false;
            for (int i = 0; i < 20000 && !again; ++i) {
              call("another");
              again = state.GetGlobal("newest").m_object.value.p == before;
            }
            found += again ? 1 : 0;
          }).join();
          call("collect");
        }
      });
      EXPECT_EQ(differences, 0) << first;
      EXPECT_GT(found, 0) << "no new object took the address: this test shows nothing";
    }
  }

  // A finalizer collects while other userdata wait for theirs. Those still have the mark of the collection before, so a
  // weak table keeps them, and loses what only they lead to: scripts must see the same in every mode.
  TEST_F(
    LuaGcUpdate,
    AFinalizerCollectsWhileOthersWait
  )
  {
    struct Mode
    {
      int workers;
      int collectors;
      bool update;
      bool sideMarks;
    };
    constexpr int kCount = 40;
    std::vector<std::string> seen;
    for (const Mode mode :
         {Mode{0, 0, false, false},
          Mode{0, 0, false, true},
          Mode{2, 0, false, true},
          Mode{2, 0, true, true},
          Mode{4, 0, true, true},
          Mode{4, 8, false, true},
          Mode{4, 8, true, true}}) {
      moho::sim_Workers = mode.workers;
      moho::lua_GcWorkers = mode.collectors;
      moho::lua_GcUpdate = mode.update;
      moho::lua_GcSideMarks = mode.sideMarks;
      std::string record;
      const int differences = Compared([&](LuaState& state) {
        Run(state, R"(
          values = setmetatable({}, {__mode = 'v'})
          both = setmetatable({}, {__mode = 'kv'})
          metas = setmetatable({}, {__mode = 'v'})
          for id = 1, 40 do values[id] = metas both[id] = metas metas[id] = metas end
          function put(id)
            values[id] = one both[id] = one metas[id] = getmetatable(one)
            key = setmetatable({ [one] = id }, {__mode = 'k'})
            if math.mod(id, 7) == 0 then held = one end
            one = nil
          end
          function look()
            text = ''
            for id = 1, 40 do
              text = text .. (values[id] and 'v' or '-') .. (both[id] and 'b' or '-') .. (metas[id] and 'm' or '-')
            end
            text = text .. ' ' .. (key and next(key) and 'k' or '-')
          end
          for i = 1, 5 do collectgarbage() end
        )");
        std::array<GCObject*, kCount + 1> waiting{};
        const auto put = [&](const int id) {
          LuaPlus::TObject value;
          value.tt = LUA_TUSERDATA;
          value.value.p = waiting[static_cast<std::size_t>(id)];
          state.GetGlobals().SetObject("one", LuaObject(&state, &value));
          Run(state, "put(" + std::to_string(id) + ")");
        };
        sOnFinalize = [&](const int id) {
          waiting[static_cast<std::size_t>(id)] = nullptr;
          Run(state, "look()");
          record += std::to_string(id) + ' ' + state.GetGlobal("text").GetString() + '\n';
          if (id % 5 == 1) {
            for (int other = 1; other <= kCount; ++other) {
              if (waiting[static_cast<std::size_t>(other)] != nullptr) {
                put(other);
              }
            }
            Run(state, "collectgarbage()");
          }
        };
        for (int turn = 0; turn < 6; ++turn) {
          Run(state, "collectgarbage(1000000) many = {}");
          for (int id = 1; id <= kCount; ++id) {
            LuaObject userdata;
            const scfa::RRef ref = userdata.AssignNewUserData(&state, &CountedType::Instance());
            static_cast<Counted*>(ref.mObj)->id = id;
            state.GetGlobals().SetObject("two", userdata);
            Run(state, "many[" + std::to_string(id) + "] = two two = {}");
            userdata.SetMetaTable(state.GetGlobal("two"));
            waiting[static_cast<std::size_t>(id)] = static_cast<GCObject*>(userdata.m_object.value.p);
          }
          Run(state, "two = nil many = nil");
          Run(state, turn % 2 == 0 ? "held = nil collectgarbage()" : "collectgarbage() held = nil collectgarbage()");
          Run(state, "look()");
          record += std::string(state.GetGlobal("text").GetString()) + ' ' +
            std::to_string(state.GetCState()->l_G->nblocks) + '\n';
        }
        sOnFinalize = nullptr;
      });
      EXPECT_EQ(differences, 0) << first;
      seen.push_back(record);
    }
    EXPECT_TRUE(seen[0].contains("vb-")) << "no finalizer found a weak table that kept a waiting userdata";
    for (std::size_t mode = 1; mode < seen.size(); ++mode) {
      EXPECT_EQ(seen[0], seen[mode]) << "mode " << mode;
    }
  }

  // A closing state takes the userdata that wait for their finalizer off their list, and the last finalizer collects.
  TEST_F(
    LuaGcUpdate,
    ACollectionWhileTheStateCloses
  )
  {
    std::vector<int> heap[3];
    for (int way = 0; way < 3; ++way) { // the plain collector, the parallel one, the one that updates
      moho::sim_Workers = way == 0 ? 0 : 3;
      moho::lua_GcSideMarks = way != 0;
      moho::lua_GcUpdate = way == 2;
      sFinalized.clear();
      const int differences = Compared([&](LuaState&) {
        for (int turn = 0; turn < 6; ++turn) {
          const int count = turn % 2 == 0 ? 300 : 14000;
          {
            LuaState closing(LuaState::LIB_BASE);
            Run(closing, "held = {} many = {} for i = 1, 5000 do many[i] = { { i } } end");
            LuaObject held = closing.GetGlobal("held");
            for (int id = 1; id <= count; ++id) {
              LuaObject userdata;
              const scfa::RRef ref = userdata.AssignNewUserData(&closing, &CountedType::Instance());
              static_cast<Counted*>(ref.mObj)->id = id;
              held.SetObject(id, userdata);
            }
            held = LuaObject();
            Run(closing, "for i = 1, 10 do many[i] = nil collectgarbage() end");
            const std::size_t before = sFinalized.size();
            sOnFinalize = [&, before](int) {
              const std::size_t done = sFinalized.size() - before;
              if (
                done == static_cast<std::size_t>(count) || (turn > 1 && done == static_cast<std::size_t>(count) / 2u)
              ) {
                Run(closing, "for i = 1, 5 do for k = 1, 900 do many[k] = { { k } } end collectgarbage() end");
                heap[way].push_back(static_cast<int>(closing.GetCState()->l_G->nblocks));
              }
            };
          }
          sOnFinalize = nullptr;
        }
        heap[way].insert(heap[way].end(), sFinalized.begin(), sFinalized.end());
      });
      EXPECT_EQ(differences, 0) << first;
    }
    EXPECT_TRUE(Same(heap[0], heap[1]));
    EXPECT_TRUE(Same(heap[0], heap[2]));
    EXPECT_GE(Stats().fullMarks, 12); // for each state its first, and one while it closes
    EXPECT_EQ(Stats().failures, 0);
  }

  // More new tables than the log takes: they are read from their links, and everything is as before. So is it when
  // another thread makes a few in the middle, with the sim's before and behind them.
  TEST_F(
    LuaGcUpdate,
    NewObjectsMissingFromTheLogAreReadFromTheLinks
  )
  {
    std::array<long, 4> rereads{};
    EXPECT_EQ(
      Compared([&](LuaState& state) {
      Run(state, kProgram);
      Run(state, "for i = 1, 5 do round(300) end collectgarbage()");
      rereads[0] = Stats().rereads;
      Run(state, "collectgarbage(1000000) many = {}"); // no collection on the way
      Run(state, "for i = 7, 700000, 7 do for k = 1, 6 do local t = {} end many[i] = {} end");
      Run(state, "collectgarbage()");
      rereads[1] = Stats().rereads;
      Run(state, "for i = 7, 700000, 14 do many[i] = nil end collectgarbage() many = nil collectgarbage()");
      Run(state, "for i = 1, 5 do round(300) end collectgarbage()");
      rereads[2] = Stats().rereads;
      Run(state, "between = { {}, {}, {} }");
      std::thread([&] {
        Run(state, "between[4] = {} between[5] = { {} }");
      }).join();
      Run(state, "between[6] = {} between[2] = nil collectgarbage() assert(between[5][1] and between[6])");
      rereads[3] = Stats().rereads;
      Run(state, "between = nil collectgarbage() for i = 1, 5 do round(300) end");
    }),
      0
    ) << first;
    EXPECT_GT(rereads[1], rereads[0]);
    EXPECT_EQ(rereads[2], rereads[1]);
    EXPECT_GT(rereads[3], rereads[2]);
    EXPECT_EQ(Stats().fullMarks, 1);
    EXPECT_EQ(Stats().failures, 0);
  }

  // Two states collected in turn by one thread, and a closed one's address used again.
  TEST_F(
    LuaGcUpdate,
    AnotherHeapStartsWithAFullMark
  )
  {
    EXPECT_EQ(
      Compared([](LuaState& state) {
      Run(state, kProgram);
      for (int i = 0; i < 6; ++i) {
        LuaState second(LuaState::LIB_BASE);
        Run(second, kProgram);
        Run(second, "round(200) round(200)");
        Run(state, "round(200) round(200)");
        Run(second, "round(200)");
      }
    }),
      0
    ) << first;
  }

  // Two heaps in turn: both get the shipped mark every time, and the memory beside them neither grows nor goes. Once
  // one is collected twice in a row, its marks are kept.
  TEST_F(
    LuaGcUpdate,
    TwoHeapsInTurnAreMarkedTheShippedWay
  )
  {
    EXPECT_EQ(
      Compared([this](LuaState& state) {
      LuaState second(LuaState::LIB_BASE);
      Run(state, kProgram);
      Run(second, kProgram);
      Run(state, "all = {} for i = 1, 30000 do all[i] = { { i } } end round(200)");
      Run(second, "round(200)");
      const std::size_t memory = SettledMemory();
      const moho::SLuaGcUpdateStats before = Stats(); // building the first one collected it several times in a row
      EXPECT_GT(memory, 0u);
      for (int i = 0; i < 20; ++i) {
        Run(state, "round(20)");
        Run(second, "round(20)");
        EXPECT_EQ(SettledMemory(), memory);
      }
      EXPECT_EQ(Stats().collections, before.collections);
      Run(second, "for i = 1, 8 do round(20) end"); // the smaller one, but so often that it takes over
      EXPECT_EQ(Stats().collections, before.collections + 1);
      Run(state, "round(20) round(20) round(20)");
      EXPECT_EQ(Stats().collections, before.collections + 3);
      EXPECT_EQ(Stats().fullMarks, before.fullMarks + 2);
    }),
      0
    ) << first;
  }

  // A small state that is collected once and closes takes nothing from the large heap: the memory made ready for that
  // one's first mark is still there.
  TEST_F(
    LuaGcUpdate,
    ASmallStateLeavesTheLargeHeapsMemory
  )
  {
    EXPECT_EQ(
      Compared([this](LuaState& state) {
      Run(state, "all = {} for i = 1, 100000 do all[i] = { { i } } end collectgarbage()");
      const std::size_t memory = SettledMemory();
      const moho::SLuaGcUpdateStats before = Stats();
      const std::size_t most = memory + (std::size_t{2} << 20); // each thread that marks begins a list of its own
      EXPECT_GT(memory, most / 2u);
      {
        LuaState small(LuaState::LIB_BASE);
        Run(small, "some = { {} } collectgarbage()");
      }
      const std::size_t kept = SettledMemory();
      EXPECT_GE(kept, memory);
      EXPECT_LE(kept, most);
      Run(state, "collectgarbage()");
      EXPECT_EQ(Stats().collections, before.collections);
      Run(state, "collectgarbage()"); // everything, into the memory that stands ready
      EXPECT_EQ(Stats().collections, before.collections + 1);
      EXPECT_EQ(Stats().fullMarks, before.fullMarks + 1);
      EXPECT_GE(Stats().memory, memory);
      EXPECT_LE(Stats().memory, most);
      Run(state, "collectgarbage()");
      EXPECT_EQ(Stats().fullMarks, before.fullMarks + 1);
    }),
      0
    ) << first;
  }

  // The thread between two collections gets no core for three seconds before each piece of its work: no collection
  // waits for it, and what it left undone changes nothing.
  TEST_F(
    LuaGcUpdate,
    ACollectionDoesNotWaitForALateThread
  )
  {
    moho::gLuaGcUpdateHoldUs = 3000000;
    std::chrono::steady_clock::duration longest{};
    EXPECT_EQ(
      Compared([&](LuaState& state) {
      Run(state, kProgram);
      Run(state, "for i = 1, 5 do round(300) end");
      for (int i = 0; i < 60; ++i) {
        const auto start = std::chrono::steady_clock::now();
        Run(state, "round(300)");
        longest = std::max(longest, std::chrono::steady_clock::now() - start);
      }
      Run(state, "for i = 1, 300 do slots[i] = {} end round(5)"); // and what was left is no less right later
      moho::gLuaGcUpdateHoldUs = 0;
      Run(state, "for i = 1, 20 do round(300) end");
    }),
      0
    ) << first;
    EXPECT_LT(longest, std::chrono::milliseconds(2500));
    EXPECT_EQ(Stats().fullMarks, 1);
    EXPECT_EQ(Stats().failures, 0);
  }

  // Collections right after a heap's first, before the thread has put any memory in place for them.
  TEST_F(
    LuaGcUpdate,
    ASecondCollectionBeforeAnythingIsReady
  )
  {
    std::vector<int> heap[2];
    for (int update = 0; update < 2; ++update) {
      moho::lua_GcUpdate = update != 0;
      EXPECT_EQ(
        Compared([&](LuaState& state) {
        for (int round = 0; round < 6; ++round) {
          moho::gLuaGcUpdateHoldUs = round < 3 ? 3000000 : 0; // no core at all, or whatever it gets by then
          LuaState another(LuaState::LIB_BASE);
          Run(another, "all = {} for i = 1, 100000 do all[i] = { { i } } end");
          for (int i = 0; i < 4; ++i) {
            Run(another, "collectgarbage() for i = 1, 100000, 9 do all[i] = { { i } } end");
            heap[update].push_back(static_cast<int>(another.GetCState()->l_G->nblocks));
          }
          Run(another, "for i = 1, 100000 do assert(all[i][1][1] == i) end");
        }
        moho::gLuaGcUpdateHoldUs = 0;
        Run(state, "collectgarbage()");
      }),
        0
      ) << first;
    }
    EXPECT_TRUE(Same(heap[0], heap[1]));
    EXPECT_GE(Stats().collections, 6 * 3);
    EXPECT_EQ(Stats().failures, 0);
  }

  // Two heaps, one of them written on a thread of its own during every step of the other's collections. Then its tables
  // go, and the other heap's take their addresses. A report left behind would hide the next write to those.
  TEST_F(
    LuaGcUpdate,
    AHeapOfAnotherThreadLeavesNothingBehind
  )
  {
    EXPECT_EQ(
      Compared([](LuaState& state) {
      Run(state, "old = {} for i = 1, 5000 do old[i] = { i } end");
      for (int round = 0; round < 4; ++round) {
        LuaState second(LuaState::LIB_BASE);
        Run(second, "ring = {} for i = 1, 100000 do ring[i] = { x = 0 } end");
        Run(second, "collectgarbage() collectgarbage()"); // from here on a table's first write is reported
        Run(state, "collectgarbage() collectgarbage()");
        std::atomic<bool> written{false};
        std::thread other([&] {
          for (int at = 1; at < 100000; at += 100) {
            Run(second, "for i = " + std::to_string(at) + ", " + std::to_string(at + 99) + " do ring[i].x = i end");
          }
          written.store(true);
          Run(second, "ring = nil collectgarbage()");
        });
        while (!written.load()) {
          Run(state, "for i = 1, 50 do old[i] = { i } end collectgarbage()");
        }
        other.join();
        Run(state, R"(
          taken = {} for i = 1, 150000 do taken[i] = { x = 0 } end
          collectgarbage() collectgarbage()
          for i = 1, 150000 do taken[i].x = { i } end
          collectgarbage()
          for i = 1, 150000 do assert(taken[i].x[1] == i) end
          taken = nil
          collectgarbage()
        )");
      }
    }),
      0
    ) << first;
  }

  // The same with the sim's state closing first: its marks are still there when another thread's tables take their
  // place.
  TEST_F(
    LuaGcUpdate,
    AClosedHeapsMarksAreNotAnotherHeaps
  )
  {
    std::atomic<bool> stop{false};
    std::thread other([&] {
      LuaState interface(LuaState::LIB_BASE);
      Run(interface, "ring = {}");
      for (int i = 1; !stop.load(); i = i % 9 + 1) {
        Run(interface, "for i = 1, " + std::to_string(i * 5000) + " do local t = {} t.x = i ring[i] = t end");
        Run(interface, "ring = {} collectgarbage()");
      }
    });
    EXPECT_EQ(
      Compared([](LuaState&) {
      for (int round = 0; round < 12; ++round) {
        LuaState state(LuaState::LIB_BASE);
        Run(state, "all = {} for i = 1, 20000 do all[i] = { x = 0 } end collectgarbage() collectgarbage()");
        Run(state, R"(
          for r = 1, 10 do
            for i = r, 20000, 3 do all[i].x = { i } end
            collectgarbage()
            for i = r, 20000, 3 do assert(all[i].x[1] == i) end
          end
        )");
      }
    }),
      0
    ) << first;
    stop.store(true);
    other.join();
  }

  // The switch off and on again, and workers gone and back: the serial collector's own lists come in between.
  TEST_F(
    LuaGcUpdate,
    ItCanBeSwitchedWhileTheHeapLives
  )
  {
    EXPECT_EQ(
      Compared([](LuaState& state) {
      Run(state, kProgram);
      for (int i = 0; i < 40; ++i) {
        moho::lua_GcUpdate = i % 4 != 1;
        moho::sim_Workers = i % 5 == 2 ? 0 : 3;
        Run(state, "round(200) round(100)");
      }
      moho::sim_Workers = 3;
    }),
      0
    ) << first;
  }

  /** Compiles `source`, a function's text, and calls it with the value on top of the stack, which it pops. */
  void Give(
    lua_State* const lua,
    const std::string& source
  )
  {
    const std::string chunk = "return " + source;
    ASSERT_EQ(luaL_loadbuffer(lua, chunk.c_str(), chunk.size(), "=test"), 0) << lua_tostring(lua, -1);
    ASSERT_EQ(LuaCallProtected(lua, 0, 1), 0) << lua_tostring(lua, -1);
    lua_insert(lua, -2);
    ASSERT_EQ(LuaCallProtected(lua, 1, 0), 0) << lua_tostring(lua, -1);
  }

  /** Pushes the global `name` below the value on top. */
  void Under(
    lua_State* const lua,
    const char* const name
  )
  {
    lua_getglobal(lua, name);
    lua_insert(lua, -2);
  }

  /** The value on top as an object, popped. */
  [[nodiscard]] LuaObject Popped(
    LuaState& state
  )
  {
    LuaObject value(&state, -1);
    lua_pop(state.GetCState(), 1);
    return value;
  }

  /** One way to store the value on top of the stack where only that place holds it; it pops the value. */
  struct Way
  {
    const char* name;
    void (*store)(LuaState& state, lua_State* lua);
  };

  int sReference = LUA_NOREF;
  constexpr int kRegistrySlot = 77;

  const Way kWays[] = {
    {"lua_settable",
     [](LuaState&, lua_State* const lua) {
    Under(lua, "h1");
    lua_pushstring(lua, "k");
    lua_insert(lua, -2);
    lua_settable(lua, -3);
    lua_pop(lua, 1);
  }},
    {"lua_rawset",
     [](LuaState&, lua_State* const lua) {
    Under(lua, "h2");
    lua_pushstring(lua, "k");
    lua_insert(lua, -2);
    lua_rawset(lua, -3);
    lua_pop(lua, 1);
  }},
    {"lua_rawseti, array",
     [](LuaState&, lua_State* const lua) {
    Under(lua, "h3");
    lua_rawseti(lua, -2, 1);
    lua_pop(lua, 1);
  }},
    {"lua_rawseti, node",
     [](LuaState&, lua_State* const lua) {
    Under(lua, "h4");
    lua_rawseti(lua, -2, 5000);
    lua_pop(lua, 1);
  }},
    {"SetObject, name",
     [](LuaState& state, lua_State*) {
    const LuaObject value = Popped(state);
    state.GetGlobal("h5").SetObject("k", value);
  }},
    {"SetObject, index",
     [](LuaState& state, lua_State*) {
    const LuaObject value = Popped(state);
    state.GetGlobal("h6").SetObject(1, value);
  }},
    {"SetObject, object",
     [](LuaState& state, lua_State*) {
    const LuaObject value = Popped(state);
    state.GetGlobal("h7").SetObject(state.GetGlobal("h1"), value);
  }},
    {"SetMetaTable, table",
     [](LuaState& state, lua_State*) {
    const LuaObject value = Popped(state);
    state.GetGlobal("h8").SetMetaTable(value);
  }},
    {"SetMetaTable, userdata",
     [](LuaState& state, lua_State*) {
    const LuaObject value = Popped(state);
    state.GetGlobal("u1").SetMetaTable(value);
  }},
    {"lua_setmetatable, table",
     [](LuaState&, lua_State* const lua) {
    Under(lua, "h9");
    (void)lua_setmetatable(lua, -2);
    lua_pop(lua, 1);
  }},
    {"lua_setmetatable, userdata",
     [](LuaState&, lua_State* const lua) {
    Under(lua, "u2");
    (void)lua_setmetatable(lua, -2);
    lua_pop(lua, 1);
  }},
    {"lua_replace, registry slot",
     [](LuaState&, lua_State* const lua) {
    lua_replace(lua, -40000 - kRegistrySlot);
  }},
    {"luaL_ref",
     [](LuaState&, lua_State* const lua) {
    luaL_unref(lua, LUA_REGISTRYINDEX, sReference);
    sReference = luaL_ref(lua, LUA_REGISTRYINDEX);
  }},
    {"lua_setfenv",
     [](LuaState&, lua_State* const lua) {
    Under(lua, "f1");
    (void)lua_setfenv(lua, -2);
    lua_pop(lua, 1);
  }},
    {"lua_setupvalue, script function",
     [](LuaState&, lua_State* const lua) {
    Under(lua, "f2");
    EXPECT_NE(lua_setupvalue(lua, -2, 1), nullptr);
    lua_pop(lua, 1);
  }},
    {"lua_setupvalue, C function",
     [](LuaState&, lua_State* const lua) {
    Under(lua, "c1");
    EXPECT_NE(lua_setupvalue(lua, -2, 1), nullptr);
    lua_pop(lua, 1);
  }},
    {"lua_replace, upvalue",
     [](LuaState&, lua_State* const lua) {
    Under(lua, "c2");
    ASSERT_EQ(LuaCallProtected(lua, 1, 0), 0) << lua_tostring(lua, -1);
  }},
    {"lua_xmove, a waiting coroutine's stack",
     [](LuaState&, lua_State* const lua) {
    lua_getglobal(lua, "t1");
    lua_State* const thread = lua_tothread(lua, -1);
    lua_pop(lua, 1);
    lua_settop(thread, 1);
    lua_xmove(lua, thread, 1);
  }},
    {"lua_replace, a coroutine's globals",
     [](LuaState&, lua_State* const lua) {
    lua_getglobal(lua, "t2");
    lua_State* const thread = lua_tothread(lua, -1);
    lua_pop(lua, 1);
    lua_xmove(lua, thread, 1);
    lua_replace(thread, LUA_GLOBALSINDEX);
  }},
    {"lua_setdefaultmetatable",
     [](LuaState&, lua_State* const lua) {
    lua_setdefaultmetatable(lua, LUA_TLIGHTUSERDATA);
  }},
#define SCRIPT_WAY(text)                                                                                               \
  {text, [](LuaState&, lua_State* const lua) {                                                                         \
    Give(lua, text);                                                                                                   \
  }}
    SCRIPT_WAY("function(v) s1.k = v end"),
    SCRIPT_WAY("function(v) s2[1] = v end"),
    SCRIPT_WAY("function(v) local key = 'k' .. 1 s3[key] = v end"),
    SCRIPT_WAY("function(v) s4[h1] = v end"),
    SCRIPT_WAY("function(v) for k in s5 do s5[k] = nil end s5[v] = true end"),
    SCRIPT_WAY("function(v) held = v end"),
    SCRIPT_WAY("function(v) rawset(s6, 'k', v) end"),
    SCRIPT_WAY("function(v) table.remove(s7) table.insert(s7, v) end"),
    SCRIPT_WAY("function(v) table.remove(s8, 1) table.insert(s8, 1, v) end"),
    SCRIPT_WAY("function(v) s9.k = nil s9.k = v end"), // through __newindex into another table
    SCRIPT_WAY("function(v) s10.k = v end"),           // through a __newindex function's rawset
    SCRIPT_WAY("function(v) s11 = { { 1, 2, v, last = 1 } } end"),
    SCRIPT_WAY("function(v) for i = 1, 40 do s12[i * 9] = i end s12.k = v for i = 1, 40 do s12[i * 9] = nil end end"),
    SCRIPT_WAY("function(v) setmetatable(s13, v) end"),
    SCRIPT_WAY("function(v) setfenv(f3, v) end"),
    SCRIPT_WAY("function(v) put(v) end"),                  // an upvalue two functions share
    SCRIPT_WAY("function(v) coroutine.resume(t3, v) end"), // a local of a coroutine
    SCRIPT_WAY("function(v) f4 = function() return v end end"),
    SCRIPT_WAY("function(v) debug.setupvalue(f5, 1, v) end"),
#undef SCRIPT_WAY
  };

  // Every way to store a value, into containers that earlier collections know: the object stays while it is there and
  // goes once the same way has put another one in its place.
  TEST_F(
    LuaGcUpdate,
    EveryWayOfStoringIsSeen
  )
  {
    for (const bool lean : {true, false}) {
      const bool shipped = std::exchange(moho::lua_LeanInterpreter, lean);
      sReference = LUA_NOREF;
      EXPECT_EQ(
        Compared([](LuaState& state) {
        lua_State* const lua = state.GetCState();
        Run(state, R"(
          other = {} watch = setmetatable({}, { __mode = 'v' })
          for i = 1, 9 do _G['h' .. i] = {} end
          for i = 1, 13 do _G['s' .. i] = {} end
          s7[1] = other s8[1] = other s8[2] = other
          setmetatable(s9, { __newindex = {} })
          setmetatable(s10, { __newindex = function(t, k, v) rawset(s10under, k, v) end }) s10under = {}
          f1 = function() end f3 = function() end
          do local up = other f2 = function() return up end end
          do local up = other f5 = function() return up end end
          do local up = other put = function(v) up = v end get = function() return up end end
          t1 = coroutine.create(function() end) t2 = coroutine.create(function() end)
          t3 = coroutine.create(function(v) while true do v = coroutine.yield() end end) coroutine.resume(t3, other)
        )");
        for (const char* const name : {"u1", "u2"}) {
          LuaObject userdata;
          (void)userdata.AssignNewUserData(&state, &CountedType::Instance());
          state.GetGlobals().SetObject(name, userdata);
        }
        lua_getglobal(lua, "other");
        lua_pushcclosure(lua, [](lua_State*) {
          return 0;
        }, 1);
        lua_setglobal(lua, "c1");
        lua_getglobal(lua, "other");
        lua_pushcclosure(lua, [](lua_State* const L) {
          lua_replace(L, lua_upvalueindex(1));
          return 0;
        }, 1);
        lua_setglobal(lua, "c2");
        lua_getglobal(lua, "other");
        lua_rawseti(lua, LUA_REGISTRYINDEX, kRegistrySlot);
        const auto collect = [&] {
          lua_setgcthreshold(lua, 0);
        }; // from here, so no chunk's registers hold anything
        collect();
        collect();
        for (int round = 0; round < 2; ++round) {
          for (const Way& way : kWays) {
            SCOPED_TRACE(way.name);
            Run(state, "fresh = { inner = { 'here' } } watch[1] = fresh");
            lua_getglobal(lua, "fresh");
            Run(state, "fresh = nil");
            way.store(state, lua);
            EXPECT_EQ(lua_gettop(lua), 0);
            for (int i = 0; i < 2; ++i) {
              collect();
              Run(state, "assert(watch[1].inner[1] == 'here')");
            }
            lua_getglobal(lua, "other");
            way.store(state, lua);
            EXPECT_EQ(lua_gettop(lua), 0);
            collect();
            Run(state, "assert(watch[1] == nil)");
          }
        }
      }),
        0
      ) << first;
      moho::lua_LeanInterpreter = shipped;
    }
    EXPECT_EQ(Stats().checked, Stats().collections);
    EXPECT_GE(Stats().collections, 2 * 2 * 3 * static_cast<int>(std::size(kWays)));
    EXPECT_EQ(Stats().failures, 0);
  }

  // What the comparison is for: a store the hook does not see leaves an object out of the marks.
  TEST_F(
    LuaGcUpdate,
    AStorePastTheHookIsReported
  )
  {
    const int differences = Compared([](LuaState& state) {
      Run(state, "holder = { a = {}, b = false } other = { x = {} } collectgarbage() collectgarbage()");
      LuaObject holder = state.GetGlobal("holder");
      LuaObject other = state.GetGlobal("other");
      auto* const table = static_cast<Table*>(holder.m_object.value.p);
      auto* const victim = static_cast<Table*>(other.m_object.value.p);
      for (int index = 0; index < (1 << table->lsizenode); ++index) {
        Node& node = table->node[index];
        if (node.i_val.tt == LUA_TBOOLEAN) {
          for (int from = 0; from < (1 << victim->lsizenode); ++from) {
            if (victim->node[from].i_val.tt == LUA_TTABLE) {
              node.i_val = victim->node[from].i_val; // no LuaTableWritten
            }
          }
        }
      }
      moho::lua_GcWorkers = 0;
      Run(state, "other.x = nil collectgarbage()");
      for (int index = 0; index < (1 << table->lsizenode); ++index) { // it was freed: take the reference out again
        if (table->node[index].i_val.tt == LUA_TTABLE) {
          table->node[index].i_val.tt = LUA_TNIL;
        }
      }
    });
    EXPECT_GT(differences, 0);
  }
} // namespace
