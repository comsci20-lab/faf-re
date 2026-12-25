// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/debug/RDebugOverlayClass.h"
#include "moho/render/RDebugOverlay.h"

namespace moho
{
  class Sim;

  class RDebugCollision : public RDebugOverlay
  {
  public:
    static scfa::RType* sType;

    /**
     * Initializes the collision-overlay vtable lane and inherited intrusive
     * debug-overlay links.
     */
    RDebugCollision();

    /**
     * Returns cached reflection descriptor for `RDebugCollision`.
     */
    [[nodiscard]]
    scfa::RType* GetClass() const override;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef() override;

    ~RDebugCollision() override;

    /**
     * Debug-overlay tick hook for rendering unit/entity collision volumes.
     */
    void Tick(Sim* sim) override;
  };

  class RDebugCollisionTypeInfo : public RDebugOverlayClass
  {
  public:
    /**
     * Initializes debug-overlay class RTTI lanes and preregisters
     * `RDebugCollision` reflection ownership.
     */
    RDebugCollisionTypeInfo();

    ~RDebugCollisionTypeInfo() override;

    /**
     * Returns the reflection type-name literal for `RDebugCollision`.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Initializes reflection metadata for `RDebugCollision`
     * (`sizeof = 0x0C`) and registers the `RDebugOverlay` base.
     */
    void Init() override;

    /**
     * Registers `RDebugOverlay` as this type's reflected base at offset 0. Its sole caller is
     * RDebugCollisionTypeInfo::Init, and the base it adds is RDebugOverlay, so it belongs here.
     */
    static void AddBase_RDebugOverlay(scfa::RType* typeInfo);
  };

} // namespace moho
