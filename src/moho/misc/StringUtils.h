// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <locale>

#include "scfa/core/containers/String.h"
#include "legacy/containers/Set.h"
#include "legacy/containers/Vector.h"

namespace fa
{
  struct string;
}

namespace moho
{

  /**
   * Join strings with a separator.
   */
  fa::string Join(const fa::vector<fa::string>& items, const char* sep);

  /**
   * scfa::StrArg,std::basic_string<char,std::char_traits<char>,std::allocator<char>> &,... Splits one URI into
   * `scheme`, `authority`, `path`, `query`, and `fragment` lanes using the original URI parser rules.
   */
  bool URI_Split(
    scfa::StrArg uri,
    fa::string* scheme,
    fa::string* authority,
    fa::string* path,
    fa::string* query,
    fa::string* fragment
  );
} // namespace moho
