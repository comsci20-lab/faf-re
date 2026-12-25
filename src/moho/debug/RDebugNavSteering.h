// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/debug/RDebugOverlay.h"

namespace moho
{
  class Sim;

  class RDebugNavSteering : public RDebugOverlay
  {
  public:
    static scfa::RType* sType;

    /**
     * Initializes the steering-overlay vtable lane and inherited intrusive
     * debug-overlay links.
     */
    RDebugNavSteering();

    /**
     * Returns cached reflection descriptor for `RDebugNavSteering`.
     */
    [[nodiscard]]
    scfa::RType* GetClass() const override;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef() override;

    ~RDebugNavSteering() override;

    /**
     * Iterates all units and draws steering target lines.
     */
    void Tick(Sim* sim) override;
  };
} // namespace moho
