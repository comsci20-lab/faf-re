// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/IEdRenderHook.h"

namespace moho
{
  IEdRenderHook* ed_Hook = nullptr;

  IEdRenderHook::IEdRenderHook() = default;

  IEdRenderHook::~IEdRenderHook() = default;

  /**
   * Installs `hook` as the editor render hook.
   */
  void ED_SetHook(
    IEdRenderHook* const hook
  )
  {
    ed_Hook = hook;
  }

  /**
   * Calls `ed_Hook->Render()` when a hook is installed.
   */
  void ED_Render()
  {
    if (ed_Hook != nullptr) {
      ed_Hook->Render();
    }
  }
} // namespace moho
