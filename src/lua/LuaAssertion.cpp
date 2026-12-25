// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "lua/LuaAssertion.h"

using namespace LuaPlus;

LuaAssertion::LuaAssertion(
  const char* const message
)
  : std::logic_error(message != nullptr ? message : "")
{}

LuaAssertion::~LuaAssertion() noexcept = default;

const char* LuaAssertion::what() const noexcept
{
  return std::logic_error::what();
}
