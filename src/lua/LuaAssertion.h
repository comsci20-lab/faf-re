// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <stdexcept>

namespace LuaPlus
{
  class LuaAssertion : public std::logic_error
  {
  public:
    using std::logic_error::logic_error;

    /**
     * Builds one Lua assertion exception object from the provided message.
     */
    explicit LuaAssertion(const char* message);

    ~LuaAssertion() noexcept override;

    [[nodiscard]]
    const char* what() const noexcept override;
  };
} // namespace LuaPlus
