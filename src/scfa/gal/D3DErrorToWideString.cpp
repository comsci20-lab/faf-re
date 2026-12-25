// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstdint>

#include "scfa/gal/Error.hpp"

namespace scfa
{
  namespace
  {
    struct D3DErrorWideText
    {
      std::uint32_t code;
      const wchar_t* text;
    };

#define SCFA_D3D_ERROR(code, text) {code, L"" text},
    constexpr D3DErrorWideText kD3DErrorWideTexts[] = {
#include "scfa/gal/D3DErrorTable.inc"
    };
#undef SCFA_D3D_ERROR
  } // namespace

  /**
   * Changed in our engine implementation: the wide form of D3DErrorToString, from the same table; L"n/a" for any
   * other code.
   */
  const wchar_t* __stdcall D3DErrorToWideString(
    const long code
  )
  {
    const std::uint32_t value = static_cast<std::uint32_t>(code);
    for (const D3DErrorWideText& entry : kD3DErrorWideTexts) {
      if (entry.code == value) {
        return entry.text;
      }
    }
    return L"n/a";
  }
} // namespace scfa
