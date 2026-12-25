// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/render/RDebugOverlay.h"

namespace moho
{
  class Sim;

  class RDebugNavPath : public RDebugOverlay
  {
  public:
    static scfa::RType* sType;

    /**
     * Initializes the nav-path overlay vtable lane and inherited intrusive
     * debug-overlay links.
     */
    RDebugNavPath();

    /**
     * Returns cached reflection descriptor for `RDebugNavPath`.
     */
    [[nodiscard]]
    scfa::RType* GetClass() const override;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef() override;

    ~RDebugNavPath() override;

    /**
     * Iterates all sim units and draws debug overlays for each navigator path.
     */
    void Tick(Sim* sim) override;
  };
} // namespace moho
