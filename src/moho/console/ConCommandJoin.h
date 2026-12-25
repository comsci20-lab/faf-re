// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Joins console tokens, for the command files of both sides.

#include <string>
#include "legacy/containers/String.h"

namespace moho
{
  /**
   * Resets output string, appends first string in `[begin,end)`, then appends
   * `separator` + each subsequent item.
   */
  [[nodiscard]] inline fa::string AppendJoinedStringRange(
    const fa::string* const begin,
    const fa::string* const end,
    const char* separator
  )
  {
    std::string joined;
    if (separator == nullptr) {
      separator = "";
    }

    if (begin != nullptr && end != nullptr && begin < end) {
      joined.append(begin->view());
      for (const fa::string* cursor = begin + 1; cursor < end; ++cursor) {
        joined.append(separator);
        joined.append(cursor->view());
      }
    }

    fa::string out;
    out.assign_owned(joined);
    return out;
  }
} // namespace moho
