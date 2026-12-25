// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace LuaPlus
{
  class LuaState;
} // namespace LuaPlus

// Added in our engine implementation, server mode (plan WPR.12): the Lua state headless
// decodes sync packets and launch configs into. headless links only the simulation's
// objects and has no user Lua state, so it keeps a plain one of its own (base library
// only: the sync and config values are plain Lua data).

namespace scfa::headless
{
  [[nodiscard]] LuaPlus::LuaState* ReplayLuaState();
} // namespace scfa::headless
