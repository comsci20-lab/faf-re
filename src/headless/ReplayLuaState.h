// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

namespace LuaPlus
{
  class LuaState;
} // namespace LuaPlus

// Engine addition, server mode (plan WPR.12): the Lua state headless decodes sync packets
// and launch configs into. headless links only the simulation's objects and has no user
// Lua state, so it keeps a plain one of its own (base library only: the sync and config
// values are plain Lua data).

namespace scfa::headless
{
  [[nodiscard]] LuaPlus::LuaState* ReplayLuaState();
} // namespace scfa::headless
