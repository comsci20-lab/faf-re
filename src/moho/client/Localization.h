// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <initializer_list>
#include <string>
#include <string_view>

#include "scfa/core/containers/String.h"
#include "legacy/containers/String.h"

namespace LuaPlus
{
  class LuaState;
}

namespace moho
{
  /**
   * LuaPlus::LuaState *, scfa::StrArg Calls global Lua `LOC(key)` and returns the localized string. If Lua call/type
   * handling throws, logs warning and falls back to `key`.
   */
  fa::string Loc(LuaPlus::LuaState* state, scfa::StrArg key);

  /**
   * Returns `text` with each "%s" replaced by the next of `args` (nothing once they run out) and each "%%" by one '%';
   * any other '%' stays as it is. Every shipped translation of these messages has one "%s".
   */
  [[nodiscard]] inline std::string LocFormat(
    const std::string_view text,
    const std::initializer_list<std::string_view> args
  )
  {
    std::string out;
    out.reserve(text.size());
    auto next = args.begin();
    for (std::size_t i = 0; i < text.size(); ++i) {
      if (text[i] == '%' && i + 1 < text.size()) {
        if (text[i + 1] == 's') {
          if (next != args.end()) {
            out += *next;
            ++next;
          }
          ++i;
          continue;
        }
        if (text[i + 1] == '%') {
          out += '%';
          ++i;
          continue;
        }
      }
      out += text[i];
    }
    return out;
  }
} // namespace moho
