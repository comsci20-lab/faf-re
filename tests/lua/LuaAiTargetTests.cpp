// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Attack targets between Lua and the engine: the global AITarget and the table every attacker function reads
// (SCR_FromLuaCopy_CAiTarget). A position that is no vector is a script error, which the script can catch.

#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"
#include "moho/ai/AITarget_LuaFuncDef.h"
#include "moho/ai/CAiTarget.h"

namespace
{
  using scfa_lua_tests::Contains;

  class LuaAiTarget : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      lua_register(L(), "AITarget", &moho::cfunc_AITarget);
      lua_register(L(), "ReadTarget", &ReadTarget);
    }

    static int ReadTarget(
      lua_State* const L
    )
    {
      moho::CAiTarget target{};
      moho::SCR_FromLuaCopy_CAiTarget(target, LuaPlus::LuaObject(LuaPlus::LuaState::CastState(L), 1));
      lua_pushnumber(L, target.position.x);
      return 1;
    }
  };

  TEST_F(
    LuaAiTarget,
    ReadsAPosition
  )
  {
    EXPECT_TRUE(Bool("local t = AITarget({1, 2, 3}) return t.Position[1] == 1 and t.Position[3] == 3"));
    EXPECT_EQ(Num("return ReadTarget({Type = 'Ground', Position = {4, 5, 6}})"), 4.0);
  }

  TEST_F(
    LuaAiTarget,
    ATableThatIsNoVectorIsAScriptError
  )
  {
    EXPECT_TRUE(Contains(ErrorOf("AITarget({})"), "get as number"));
    EXPECT_TRUE(Contains(ErrorOf("AITarget({1, 'x', 3})"), "get as number"));
    EXPECT_TRUE(Contains(ErrorOf("ReadTarget({Type = 'Ground', Position = {}})"), "get as number"));
    EXPECT_TRUE(Contains(ErrorOf("ReadTarget({Type = 'Ground'})"), "index"));
    EXPECT_FALSE(Bool("return (pcall(AITarget, {}))"));
  }
} // namespace
