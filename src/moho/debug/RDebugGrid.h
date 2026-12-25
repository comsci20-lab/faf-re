// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/debug/RDebugOverlay.h"

namespace moho
{
  class Sim;

  class RDebugGrid : public RDebugOverlay
  {
  public:
    static scfa::RType* sType;

    /**
     * Initializes the grid-overlay vtable lane and inherited intrusive
     * debug-overlay links.
     */
    RDebugGrid();

    /**
     * Returns cached reflection descriptor for `RDebugGrid`.
     */
    [[nodiscard]]
    scfa::RType* GetClass() const override;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef() override;

    ~RDebugGrid() override;

    /**
     * Drives world-grid overlay rendering for the active sim map.
     */
    void Tick(Sim* sim) override;
  };
} // namespace moho
