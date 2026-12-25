// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/debug/RDebugOverlay.h"

namespace moho
{
  class Sim;

  class RDebugRadar : public RDebugOverlay
  {
  public:
    static scfa::RType* sType;

    /**
     * Initializes the radar-overlay vtable lane and inherited intrusive
     * debug-overlay links.
     */
    RDebugRadar();

    /**
     * Returns cached reflection descriptor for `RDebugRadar`.
     */
    [[nodiscard]]
    scfa::RType* GetClass() const override;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef() override;

    ~RDebugRadar() override;

    /**
     * Drives radar-debug overlay rendering for active recon data.
     */
    void Tick(Sim* sim) override;
  };
} // namespace moho
