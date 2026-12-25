// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class RUnitBlueprintGeneralTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RUnitBlueprintGeneral`.
     */
    RUnitBlueprintGeneralTypeInfo();

    ~RUnitBlueprintGeneralTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RUnitBlueprintGeneral` size and publishes general field metadata.
     */
    void Init() override;

  private:
    /**
     * Registers `RUnitBlueprintGeneral` field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  class RUnitBlueprintDisplayTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RUnitBlueprintDisplay`.
     */
    RUnitBlueprintDisplayTypeInfo();

    ~RUnitBlueprintDisplayTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RUnitBlueprintDisplay` size and publishes display field metadata.
     */
    void Init() override;

  private:
    /**
     * Registers `RUnitBlueprintDisplay` field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  class RUnitBlueprintPhysicsTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RUnitBlueprintPhysics`.
     */
    RUnitBlueprintPhysicsTypeInfo();

    ~RUnitBlueprintPhysicsTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RUnitBlueprintPhysics` size and publishes physics field metadata.
     */
    void Init() override;

  private:
    /**
     * Registers `RUnitBlueprintPhysics` field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);

    /**
     * Appends an `ERuleBPUnitMovementType` reflected field entry.
     */
    static scfa::RField* AddFieldMovementType(scfa::RType* typeInfo, const char* fieldName, int offset);

    /**
     * Appends a `vector<float>` reflected field entry.
     */
    static scfa::RField* AddFieldVectorFloat(scfa::RType* typeInfo, const char* fieldName, int offset);
  };

  class RUnitBlueprintAirTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RUnitBlueprintAir`.
     */
    RUnitBlueprintAirTypeInfo();

    ~RUnitBlueprintAirTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RUnitBlueprintAir` size and publishes air field metadata.
     */
    void Init() override;

  private:
    /**
     * Registers `RUnitBlueprintAir` field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  class RUnitBlueprintTransportTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RUnitBlueprintTransport`.
     */
    RUnitBlueprintTransportTypeInfo();

    ~RUnitBlueprintTransportTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RUnitBlueprintTransport` size and publishes transport field metadata.
     */
    void Init() override;

  private:
    /**
     * Registers `RUnitBlueprintTransport` field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  class RUnitBlueprintAITypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RUnitBlueprintAI`.
     */
    RUnitBlueprintAITypeInfo();

    ~RUnitBlueprintAITypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RUnitBlueprintAI` size and publishes AI field metadata.
     */
    void Init() override;

  private:
    /**
     * Registers `RUnitBlueprintAI` field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  class RUnitBlueprintDefenseTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RUnitBlueprintDefense`.
     */
    RUnitBlueprintDefenseTypeInfo();

    ~RUnitBlueprintDefenseTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RUnitBlueprintDefense` size and publishes defense field metadata.
     */
    void Init() override;

  private:
    /**
     * Registers `RUnitBlueprintDefense` field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  class RUnitBlueprintIntelTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RUnitBlueprintIntel`.
     */
    RUnitBlueprintIntelTypeInfo();

    ~RUnitBlueprintIntelTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RUnitBlueprintIntel` size and publishes intel field metadata.
     */
    void Init() override;

  private:
    /**
     * Registers `RUnitBlueprintIntel` field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);

    /**
     * Appends an `SMinMax<uint32_t>` reflected field entry.
     */
    static scfa::RField* AddFieldSMinMaxUInt(scfa::RType* typeInfo, const char* fieldName, int offset);
  };

  class RUnitBlueprintEconomyTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RUnitBlueprintEconomy`.
     */
    RUnitBlueprintEconomyTypeInfo();

    ~RUnitBlueprintEconomyTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RUnitBlueprintEconomy` size and publishes economy field metadata.
     */
    void Init() override;

  private:
    /**
     * Registers `RUnitBlueprintEconomy` field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  class RUnitBlueprintWeaponTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RUnitBlueprintWeapon`.
     */
    RUnitBlueprintWeaponTypeInfo();

    ~RUnitBlueprintWeaponTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RUnitBlueprintWeapon` size and publishes weapon field metadata.
     */
    void Init() override;

  private:
    /**
     * Registers `RUnitBlueprintWeapon` field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  /**
   * Materializes and startup-registers `RUnitBlueprintGeneralTypeInfo`.
   */
  void register_RUnitBlueprintGeneralTypeInfo();

  /**
   * Materializes and startup-registers `RUnitBlueprintDisplayTypeInfo`.
   */
  void register_RUnitBlueprintDisplayTypeInfo();

  /**
   * Materializes and startup-registers `RUnitBlueprintPhysicsTypeInfo`.
   */
  void register_RUnitBlueprintPhysicsTypeInfo();

  /**
   * Materializes and startup-registers `RUnitBlueprintAirTypeInfo`.
   */
  void register_RUnitBlueprintAirTypeInfo();

  /**
   * Materializes and startup-registers `RUnitBlueprintTransportTypeInfo`.
   */
  void register_RUnitBlueprintTransportTypeInfo();

  /**
   * Materializes and startup-registers `RUnitBlueprintAITypeInfo`.
   */
  void register_RUnitBlueprintAITypeInfo();

  /**
   * Materializes and startup-registers `RUnitBlueprintDefenseTypeInfo`.
   */
  void register_RUnitBlueprintDefenseTypeInfo();

  /**
   * Materializes and startup-registers `RUnitBlueprintIntelTypeInfo`.
   */
  void register_RUnitBlueprintIntelTypeInfo();

  /**
   * Materializes and startup-registers `RUnitBlueprintEconomyTypeInfo`.
   */
  void register_RUnitBlueprintEconomyTypeInfo();

  /**
   * Materializes and startup-registers `RUnitBlueprintWeaponTypeInfo`.
   */
  void register_RUnitBlueprintWeaponTypeInfo();
} // namespace moho
