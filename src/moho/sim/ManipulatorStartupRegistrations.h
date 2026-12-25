// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace moho
{
  class CScrLuaInitForm;

  CScrLuaInitForm* register_sim_SimInits_mForms_offVariant1();

  CScrLuaInitForm* register_sim_SimInits_mForms_offVariant2();

  /**
   * Declares `CAimManipulator` as deriving from `IAniManipulator` for the Lua class system, so `moho.AimManipulator`
   * carries `moho.manipulator_methods` in its array part.
   */
  CScrLuaInitForm* register_CAimManipulatorLuaBaseClass();

  /**
   * Registers `CAimManipulator` RTTI startup owner and installs process-exit
   * cleanup.
   */
  void register_CAimManipulatorTypeInfo();

  /**
   * Allocates and stores the startup metatable-factory index for
   * `CAimManipulator`.
   */
  int register_CScrLuaMetatableFactory_CAimManipulator_Index();

  /**
   * Allocates and stores the startup metatable-factory index for
   * `IAniManipulator`.
   */
  int register_CScrLuaMetatableFactory_IAniManipulator_Index();

  CScrLuaInitForm* register_sim_SimInits_mForms_offVariant4();

  /**
   * Declares `CBoneEntityManipulator` as deriving from `IAniManipulator` for the Lua class system, so
   * `moho.BoneEntityManipulator` carries `moho.manipulator_methods` in its array part.
   */
  CScrLuaInitForm* register_CBoneEntityManipulatorLuaBaseClass();

  /**
   * Allocates and stores the startup metatable-factory index for
   * `CBoneEntityManipulator`.
   */
  int register_CScrLuaMetatableFactory_CBoneEntityManipulator_Index();

  CScrLuaInitForm* register_sim_SimInits_mForms_offVariant6();

  /**
   * Declares `CBuilderArmManipulator` as deriving from `IAniManipulator` for the Lua class system, so
   * `moho.BuilderArmManipulator` carries `moho.manipulator_methods` in its array part.
   */
  CScrLuaInitForm* register_CBuilderArmManipulatorLuaBaseClass();

  CScrLuaInitForm* register_sim_SimInits_mForms_offVariant8();

  /**
   * Declares `CFootPlantManipulator` as deriving from `IAniManipulator` for the Lua class system, so
   * `moho.FootPlantManipulator` carries `moho.manipulator_methods` in its array part.
   */
  CScrLuaInitForm* register_CFootPlantManipulatorLuaBaseClass();

  /**
   * Allocates/stores the startup Lua metatable-factory index lane for
   * `CBuilderArmManipulator`.
   */
  int register_CScrLuaMetatableFactory_CBuilderArmManipulator_Index();

  /**
   * Allocates/stores the startup Lua metatable-factory index lane for
   * `CCollisionManipulator`.
   */
  int register_CScrLuaMetatableFactory_CCollisionManipulator_Index();

  /**
   * Allocates/stores the startup Lua metatable-factory index lane for
   * `CFootPlantManipulator`.
   */
  int register_CScrLuaMetatableFactory_CFootPlantManipulator_Index();

  CScrLuaInitForm* register_sim_SimInits_mForms_offVariant9();

  CScrLuaInitForm* register_sim_SimInits_mForms_off_F59B34_mFactory();

  /**
   * Declares `CAnimationManipulator` as deriving from `IAniManipulator` for the Lua class system, so
   * `moho.AnimationManipulator` carries `moho.manipulator_methods` in its array part.
   */
  CScrLuaInitForm* register_CAnimationManipulatorLuaBaseClass();

  /**
   * Registers startup reflection metadata for `std::vector<bool>` and installs
   * process-exit cleanup.
   */
  void register_RVectorType_bool();

  /**
   * Allocates/stores the startup Lua metatable-factory index lane for
   * `CAnimationManipulator`.
   */
  int register_CScrLuaMetatableFactory_CAnimationManipulator_Index();

  /**
   * Allocates/stores the startup Lua metatable-factory index lane for
   * `CRotateManipulator`.
   */
  int register_CScrLuaMetatableFactory_CRotateManipulator_Index();

  /**
   * Allocates/stores the startup Lua metatable-factory index lane for
   * `CSlaveManipulator`.
   */
  int register_CScrLuaMetatableFactory_CSlaveManipulator_Index();

  /**
   * Allocates/stores the startup Lua metatable-factory index lane for
   * `CSlideManipulator`.
   */
  int register_CScrLuaMetatableFactory_CSlideManipulator_Index();

  /**
   * Allocates/stores the startup Lua metatable-factory index lane for
   * `CStorageManipulator`.
   */
  int register_CScrLuaMetatableFactory_CStorageManipulator_Index();

  /**
   * Allocates/stores the startup Lua metatable-factory index lane for
   * `CThrustManipulator`.
   */
  int register_CScrLuaMetatableFactory_CThrustManipulator_Index();

  CScrLuaInitForm* register_sim_SimInits_mForms_offVariant11();

  /**
   * Declares `CRotateManipulator` as deriving from `IAniManipulator` for the Lua class system, so
   * `moho.RotateManipulator` carries `moho.manipulator_methods` in its array part.
   */
  CScrLuaInitForm* register_CRotateManipulatorLuaBaseClass();

  CScrLuaInitForm* register_sim_SimInits_mForms_offVariant13();

  /**
   * Declares `CSlaveManipulator` as deriving from `IAniManipulator` for the Lua class system, so
   * `moho.SlaveManipulator` carries `moho.manipulator_methods` in its array part.
   */
  CScrLuaInitForm* register_CSlaveManipulatorLuaBaseClass();

  CScrLuaInitForm* register_sim_SimInits_mForms_offVariant15();

  /**
   * Declares `CSlideManipulator` as deriving from `IAniManipulator` for the Lua class system, so
   * `moho.SlideManipulator` carries `moho.manipulator_methods` in its array part.
   */
  CScrLuaInitForm* register_CSlideManipulatorLuaBaseClass();

  CScrLuaInitForm* register_sim_SimInits_mForms_offVariant17();

  /**
   * Declares `CStorageManipulator` as deriving from `IAniManipulator` for the Lua class system, so
   * `moho.StorageManipulator` carries `moho.manipulator_methods` in its array part.
   */
  CScrLuaInitForm* register_CStorageManipulatorLuaBaseClass();

  CScrLuaInitForm* register_sim_SimInits_mForms_offVariant19();

  /**
   * Declares `CThrustManipulator` as deriving from `IAniManipulator` for the Lua class system, so
   * `moho.ThrustManipulator` carries `moho.manipulator_methods` in its array part.
   */
  CScrLuaInitForm* register_CThrustManipulatorLuaBaseClass();
} // namespace moho
