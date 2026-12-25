// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "moho/resource/blueprints/RUnitBlueprint.h"

namespace moho
{
  /**
   * Owns the reflected enum descriptor for `ERuleBPUnitBuildRestriction`.
   */
  class ERuleBPUnitBuildRestrictionTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Constructs and preregisters the reflected enum descriptor for
     * `ERuleBPUnitBuildRestriction`.
     */
    ERuleBPUnitBuildRestrictionTypeInfo();

    ~ERuleBPUnitBuildRestrictionTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    /**
     * Registers the reflected `ERuleBPUnitBuildRestriction` token/value table.
     */
    static void AddEnums(scfa::REnumType* typeInfo);
  };

  /**
   * Owns the reflected enum descriptor for `ERuleBPUnitWeaponBallisticArc`.
   */
  class ERuleBPUnitWeaponBallisticArcTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Constructs and preregisters the reflected enum descriptor for
     * `ERuleBPUnitWeaponBallisticArc`.
     */
    ERuleBPUnitWeaponBallisticArcTypeInfo();

    ~ERuleBPUnitWeaponBallisticArcTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    /**
     * Registers the reflected `ERuleBPUnitWeaponBallisticArc`
     * token/value table.
     */
    static void AddEnums(scfa::REnumType* typeInfo);
  };

  /**
   * Owns the reflected enum descriptor for `ERuleBPUnitWeaponTargetType`.
   */
  class ERuleBPUnitWeaponTargetTypeTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Constructs and preregisters the reflected enum descriptor for
     * `ERuleBPUnitWeaponTargetType`.
     */
    ERuleBPUnitWeaponTargetTypeTypeInfo();

    ~ERuleBPUnitWeaponTargetTypeTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    /**
     * Registers the reflected `ERuleBPUnitWeaponTargetType` token/value
     * table.
     */
    static void AddEnums(scfa::REnumType* typeInfo);
  };

  /**
   * Owns the reflected enum descriptor for `ERuleBPUnitMovementType`.
   */
  class ERuleBPUnitMovementTypeTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Constructs and preregisters the reflected enum descriptor for
     * `ERuleBPUnitMovementType`.
     */
    ERuleBPUnitMovementTypeTypeInfo();

    ~ERuleBPUnitMovementTypeTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    /**
     * Registers the reflected `ERuleBPUnitMovementType` token/value table.
     */
    static void AddEnums(scfa::REnumType* typeInfo);
  };

  /**
   * Owns the reflected enum descriptor for `ERuleBPUnitCommandCaps`.
   */
  class ERuleBPUnitCommandCapsTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Constructs and preregisters the reflected enum descriptor for
     * `ERuleBPUnitCommandCaps`.
     */
    ERuleBPUnitCommandCapsTypeInfo();

    ~ERuleBPUnitCommandCapsTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    /**
     * Registers the reflected `ERuleBPUnitCommandCaps` token/value table.
     */
    static void AddEnums(scfa::REnumType* typeInfo);
  };

  /**
   * Owns the reflected enum descriptor for `ERuleBPUnitToggleCaps`.
   */
  class ERuleBPUnitToggleCapsTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Constructs and preregisters the reflected enum descriptor for
     * `ERuleBPUnitToggleCaps`.
     */
    ERuleBPUnitToggleCapsTypeInfo();

    ~ERuleBPUnitToggleCapsTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    /**
     * Registers the reflected `ERuleBPUnitToggleCaps` token/value table.
     */
    static void AddEnums(scfa::REnumType* typeInfo);
  };

  /**
   * Owns the reflected enum descriptor for `UnitWeaponRangeCategory`.
   */
  class UnitWeaponRangeCategoryTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Constructs and preregisters the reflected enum descriptor for
     * `UnitWeaponRangeCategory`.
     */
    UnitWeaponRangeCategoryTypeInfo();

    ~UnitWeaponRangeCategoryTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    /**
     * Registers the reflected `UnitWeaponRangeCategory` token/value table.
     */
    static void AddEnums(scfa::REnumType* typeInfo);
  };

  /**
   * Constructs/preregisters `ERuleBPUnitBuildRestrictionTypeInfo`.
   */
  void register_ERuleBPUnitBuildRestrictionTypeInfo();

  /**
   * Constructs/preregisters `ERuleBPUnitWeaponBallisticArcTypeInfo`.
   */
  void register_ERuleBPUnitWeaponBallisticArcTypeInfo();

  /**
   * Constructs/preregisters `ERuleBPUnitWeaponTargetTypeTypeInfo`.
   */
  void register_ERuleBPUnitWeaponTargetTypeTypeInfo();

  /**
   * Constructs/preregisters `ERuleBPUnitMovementTypeTypeInfo`.
   */
  void register_ERuleBPUnitMovementTypeTypeInfo();

  /**
   * Constructs/preregisters `ERuleBPUnitCommandCapsTypeInfo`.
   */
  void register_ERuleBPUnitCommandCapsTypeInfo();

  /**
   * Constructs/preregisters `ERuleBPUnitToggleCapsTypeInfo`.
   */
  void register_ERuleBPUnitToggleCapsTypeInfo();

  /**
   * Constructs/preregisters `UnitWeaponRangeCategoryTypeInfo`.
   */
  void register_UnitWeaponRangeCategoryTypeInfo();
} // namespace moho
