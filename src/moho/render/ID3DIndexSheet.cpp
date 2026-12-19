// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "ID3DIndexSheet.h"

namespace moho
{
  ID3DIndexSheet::ID3DIndexSheet() = default;

  /**
   * Defaulted destructor body — compiler emits a 2-insn vtable-set + retn and a
   * separate scalar-deleting thunk.
   */
  ID3DIndexSheet::~ID3DIndexSheet() = default;
} // namespace moho
