// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <fstream>
#include <iterator>
#include <string>

namespace scfa_lua_tests
{
  /**
   * @brief A chunk that makes the real module of Display mode and Resolution (data/scfa/modules/lua/ui/screenmode.lua)
   * the global `ScreenMode`, for the `import` of a test to return.
   */
  [[nodiscard]] inline std::string ScreenModeModule()
  {
    std::ifstream in(std::string(SCFA_LAUNCHER_LUA_DIR) + "/../screenmode.lua", std::ios::binary);
    return "ScreenMode = setmetatable({}, { __index = _G }) setfenv(1, ScreenMode)\n" +
      std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  }
} // namespace scfa_lua_tests
