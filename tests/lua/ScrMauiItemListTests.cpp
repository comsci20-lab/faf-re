// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// ItemList:GetItem (src/moho/ui/CMauiItemList.cpp) with an index the list doesn't have, such as the -1 of
// GetSelection while nothing is selected: a script error, where the text was read from the memory beside the list.

#include <gtest/gtest.h>

#include "LuaTestSupport.h"
#include "moho/ui/UiRuntimeTypes.h"

namespace
{
  class ScrMauiItemList : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      // What the control's constructor takes from /lua/lazyvar.lua.
      Run("import = function(path) return { Create = function(value) return { value } end } end");
      Run("list = {}");
      lua_pushcclosure(L(), &moho::cfunc_CMauiItemListGetItem, 0);
      lua_setglobal(L(), "GetItem");
    }
  };

  TEST_F(
    ScrMauiItemList,
    GetItemAnswersOnlyForTheListsOwnRows
  )
  {
    LuaPlus::LuaObject table = Run("return list");
    moho::CMauiItemList list(&table, nullptr);
    for (const char* index : {"-1", "0", "7"}) {
      const std::string error = ErrorOf(std::string("GetItem(list, ") + index + ")");
      EXPECT_TRUE(scfa_lua_tests::Contains(error, "GetItem: slot")) << index << " of an empty list: " << error;
    }
    list.AddItem(fa::string("first"));
    list.AddItem(fa::string("second"));
    EXPECT_EQ(Str("return GetItem(list, 0)"), "first");
    EXPECT_EQ(Str("return GetItem(list, 1)"), "second");
    for (const char* index : {"-1", "2"}) {
      const std::string error = ErrorOf(std::string("GetItem(list, ") + index + ")");
      EXPECT_TRUE(scfa_lua_tests::Contains(error, "GetItem: slot")) << index << " of two: " << error;
    }
  }
} // namespace
