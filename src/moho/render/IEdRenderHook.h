// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

namespace moho
{
  /**
   * Callback the in-engine editor installs through `ED_SetHook` to draw its own
   * overlay at the end of `WRenViewport::RenderUI`.
   */
  class IEdRenderHook
  {
  public:
    /**
     * Pure virtual; the definition in IEdRenderHook.cpp is the out-of-line body a pure virtual destructor still needs.
     */
    virtual ~IEdRenderHook() = 0;

    /**
     * Draws the editor overlay for the current head. Dispatched only by
     * `ED_Render` and its inlined copy in `WRenViewport::RenderUI`.
     */
    virtual void Render() = 0;

  protected:
    IEdRenderHook();
  };

  /**
   * The installed editor render hook, or null (always null in the game).
   */
  extern IEdRenderHook* ed_Hook;

  /**
   * Installs `hook` as the editor render hook (`ed_Hook = hook`).
   */
  void ED_SetHook(IEdRenderHook* hook);

  /**
   * Calls `ed_Hook->Render()` when a hook is installed. Returns nothing: with
   * no hook.
   */
  void ED_Render();
} // namespace moho
