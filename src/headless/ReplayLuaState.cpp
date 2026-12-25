// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation, server mode (plan WPR.12): see
// ReplayLuaState.h.

#include "headless/ReplayLuaState.h"

#include "lua/LuaObject.h"

namespace scfa::headless
{
  LuaPlus::LuaState* ReplayLuaState()
  {
    static LuaPlus::LuaState sState(LuaPlus::LuaState::LIB_BASE);
    return &sState;
  }
} // namespace scfa::headless
