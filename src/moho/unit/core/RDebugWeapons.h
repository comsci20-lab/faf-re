// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/debug/RDebugOverlay.h"

namespace moho
{
  class Sim;

  class RDebugWeapons : public RDebugOverlay
  {
  public:
    static scfa::RType* sType;

    /**
     * Initializes the weapons-overlay vtable lane and inherited intrusive
     * debug-overlay links.
     */
    RDebugWeapons();

    /**
     * Returns cached reflection descriptor for `RDebugWeapons`.
     */
    [[nodiscard]]
    scfa::RType* GetClass() const override;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef() override;

    ~RDebugWeapons() override;

    /**
     * Draws per-unit weapon range circles and world-space weapon labels.
     */
    void Tick(Sim* sim) override;
  };
} // namespace moho
