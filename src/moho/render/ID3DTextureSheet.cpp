// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "ID3DTextureSheet.h"

namespace moho
{
  scfa::RType* ID3DTextureSheet::sType = nullptr;

  /**
   * Defaulted destructor body — compiler emits a 2-insn vtable-set + retn and a
   * separate scalar-deleting thunk.
   */
  ID3DTextureSheet::~ID3DTextureSheet() = default;
} // namespace moho
