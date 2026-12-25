// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/debug/RDebugOverlay.h"

namespace moho
{
  class Sim;

  class RDebugNavWaypoints : public RDebugOverlay
  {
  public:
    static scfa::RType* sType;

    /**
     * Initializes the waypoint-overlay vtable lane and inherited intrusive
     * debug-overlay links.
     */
    RDebugNavWaypoints();

    /**
     * Returns cached reflection descriptor for `RDebugNavWaypoints`.
     */
    [[nodiscard]]
    scfa::RType* GetClass() const override;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef() override;

    ~RDebugNavWaypoints() override;

    /**
     * Iterates all units and draws steering waypoint circles.
     */
    void Tick(Sim* sim) override;
  };
} // namespace moho
