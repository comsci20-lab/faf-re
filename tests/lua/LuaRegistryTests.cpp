// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The functions the engine registers for Lua (moho/lua/CScrLuaInitForm.h). RunInits binds a set's functions one after
// the other, so of two with the same name Lua gets the one bound last and the other can't be reached. Two files
// registered ScfaNet_Links with different answers that way, and the lobby read the answer it never got.

#include <set>
#include <string>
#include <utility>
#include <gtest/gtest.h>

#include "moho/lua/CScrLuaInitForm.h"

namespace
{
  TEST(
    LuaRegistry,
    NoFunctionIsRegisteredTwice
  )
  {
    std::size_t functions = 0;
    for (moho::CScrLuaInitFormSet* set = moho::CScrLuaInitFormSet::GetFirst(); set != nullptr; set = set->GetNext()) {
      std::set<std::pair<std::string, std::string>> seen;
      for (const moho::CScrLuaInitForm* form = set->mForms; form != nullptr; form = form->mNextInSet) {
        const std::string group = form->mGroupName != nullptr ? form->mGroupName : "";
        const std::string name = form->mName != nullptr ? form->mName : "";
        EXPECT_TRUE(seen.emplace(group, name).second) << set->mSetName << ": " << group << " " << name;
        ++functions;
      }
    }
    EXPECT_GT(functions, 0u);
  }
} // namespace
