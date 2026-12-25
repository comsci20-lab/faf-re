// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class RProjectileBlueprintDisplayTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RProjectileBlueprintDisplay`.
     */
    RProjectileBlueprintDisplayTypeInfo();

    ~RProjectileBlueprintDisplayTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RProjectileBlueprintDisplay` size and publishes display field
     * metadata.
     */
    void Init() override;

  private:
    /**
     * Registers projectile display field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  class RProjectileBlueprintEconomyTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RProjectileBlueprintEconomy`.
     */
    RProjectileBlueprintEconomyTypeInfo();

    ~RProjectileBlueprintEconomyTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RProjectileBlueprintEconomy` size and publishes economy field
     * metadata.
     */
    void Init() override;

  private:
    /**
     * Registers projectile economy field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  class RProjectileBlueprintPhysicsTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RProjectileBlueprintPhysics`.
     */
    RProjectileBlueprintPhysicsTypeInfo();

    ~RProjectileBlueprintPhysicsTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RProjectileBlueprintPhysics` size and publishes physics field
     * metadata.
     */
    void Init() override;

  private:
    /**
     * Registers projectile physics field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  /**
   * Materializes and startup-registers `RProjectileBlueprintDisplayTypeInfo`.
   */
  void register_RProjectileBlueprintDisplayTypeInfo();

  /**
   * Materializes and startup-registers `RProjectileBlueprintEconomyTypeInfo`.
   */
  void register_RProjectileBlueprintEconomyTypeInfo();

  /**
   * Materializes and startup-registers `RProjectileBlueprintPhysicsTypeInfo`.
   */
  void register_RProjectileBlueprintPhysicsTypeInfo();
} // namespace moho
