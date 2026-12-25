// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/containers/FastVector.h"
#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/String.h"
#include "moho/containers/BVSet.h"
#include "moho/entity/EntityCategoryHelper.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class CArmyStatItem;
  struct RBlueprint;
  struct RUnitBlueprint;

  enum ETriggerOperator : std::int32_t
  {
    TRIGGER_GreaterThan = 0,
    TRIGGER_GreaterThanOrEqual = 1,
    TRIGGER_LessThan = 2,
    TRIGGER_LessThanOrEqual = 3,
  };

  struct SCondition
  {
    static scfa::RType* sType;
    [[nodiscard]] static scfa::RType* StaticGetClass();

    void MemberDeserialize(scfa::ReadArchive* archive);

    void MemberSerialize(scfa::WriteArchive* archive) const;

    CArmyStatItem* mItem;
    ETriggerOperator mOp;
    BVSet<const RBlueprint*, EntityCategoryHelper> mCat;
    float mVal;
  };

  struct STrigger
  {
    static scfa::RType* sType;
    [[nodiscard]] static scfa::RType* StaticGetClass();

    /**
     * Initializes trigger string state and binds inline fastvector storage for two SCondition lanes.
     */
    STrigger();

    /**
     * Releases condition category bit-storage lanes, resets fastvector storage to inline, and clears trigger name.
     */
    ~STrigger();

    void MemberDeserialize(scfa::ReadArchive* archive);

    void MemberSerialize(scfa::WriteArchive* archive) const;

    fa::string mName;
    scfa::fastvector_n<SCondition, 2> mConditions;
  };

  void register_ETriggerOperatorTypeInfo();

  void register_ETriggerOperatorPrimitiveSerializer();

  void register_SConditionTypeInfo();

  void register_STriggerTypeInfo();

  void register_desktop_path_string();

  void register_fastvector_SCondition_type();

  void register_shared_ptr_STrigger_type();

  void register_map_RUnitBlueprintFloat_type();

  void register_stats_CArmyStatItem_type();

  void register_map_StringCArmyStatItemPtr_type();
} // namespace moho
