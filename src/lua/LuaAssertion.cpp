// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include "lua/LuaAssertion.h"

using namespace LuaPlus;

/**
 * Address: 0x00457880
 */
LuaAssertion::LuaAssertion(
  const char* const message
)
  : std::logic_error(message != nullptr ? message : "")
{}

/**
 * Address: 0x00457920
 */
LuaAssertion::~LuaAssertion() noexcept = default;

/**
 * Address: 0x00408580
 */
const char* LuaAssertion::what() const noexcept
{
  return std::logic_error::what();
}
