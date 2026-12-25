// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "ID3DRenderTarget.h"

namespace moho
{
  ID3DRenderTarget::ID3DRenderTarget() = default;

  /**
   * Defaulted destructor body — compiler emits a 2-insn vtable-set + retn and a
   * separate scalar-deleting thunk. Both addresses cover this defaulted dtor.
   */
  ID3DRenderTarget::~ID3DRenderTarget() = default;
} // namespace moho
