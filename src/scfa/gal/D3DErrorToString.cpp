// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// A plain text table: the Linux client links it too (issue #255).
#include <cstdint>

#include "scfa/gal/Error.hpp"

namespace scfa
{
  namespace
  {
    struct D3DErrorText
    {
      std::uint32_t code;
      const char* text;
    };

#define SCFA_D3D_ERROR(code, text) {code, text},
    constexpr D3DErrorText kD3DErrorTexts[] = {
#include "scfa/gal/D3DErrorTable.inc"
    };
#undef SCFA_D3D_ERROR
  } // namespace

  /**
   * Changed in our engine implementation: a short text for each HRESULT the renderers can meet (D3DErrorTable.inc),
   * "n/a" for any other code.
   */
  const char* __stdcall D3DErrorToString(
    const long code
  )
  {
    const std::uint32_t value = static_cast<std::uint32_t>(code);
    for (const D3DErrorText& entry : kD3DErrorTexts) {
      if (entry.code == value) {
        return entry.text;
      }
    }
    return "n/a";
  }
} // namespace scfa
