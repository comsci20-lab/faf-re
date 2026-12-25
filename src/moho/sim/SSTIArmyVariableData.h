// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/containers/BVIntSet.h"
#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/String.h"
#include "legacy/containers/Vector.h"
#include "moho/entity/EntityCategoryLookupResolver.h"
#include "moho/sim/CSimArmyEconomyInfo.h"
#include "moho/sim/SOCellPos.h"
#include "moho/math/Vector2.h"

namespace moho
{
  struct SFootprint;

  /**
   * The path preview the sim publishes to an army
   * (`CArmyImpl::SetPathPreview`): the cells of the last accepted preview path
   * and the footprint it was searched with, which the UI draws
   * (`DrawPathPreview`).
   */
  struct SArmyPathPreview
  {
    fa::vector<SOCellPos> mCells;
    const SFootprint* mFootprint = nullptr;
  };

  /**
   * Network/sync variable payload for per-army runtime state.
   * Field coverage follows FA + Moho serializer/copy evidence; unresolved sub-ranges
   * remain explicit offset-scoped runtime blocks.
   */
  struct SSTIArmyVariableData
  {
    static scfa::RType* sType;

    SEconTotals mEconomyTotals;
    BVIntSet mNeutrals;
    BVIntSet mAllies;
    BVIntSet mEnemies;
    std::uint8_t mIsAlly;
    BVIntSet mValidCommandSources;
    std::uint32_t mPlayerColorBgra;
    std::uint32_t mArmyColorBgra;
    fa::string mArmyType;
    std::int32_t mFaction;
    std::uint8_t mUseWholeMap;
    SArmyPathPreview mPathPreview;
    std::uint8_t mShowScore;
    EntityCategorySet mCategoryFilterSet;
    std::uint8_t mIsOutOfGame;
    moho::math::Vector2f mArmyStart;
    std::int32_t mNoRushTimer;
    float mNoRushRadius;
    moho::math::Vector2f mNoRushOffset;
    float mHandicapValue;
    float mHandicapExtra;
    std::uint8_t mIsResourceSharingEnabled;

    /**
     * Initializes army variable payload defaults (economy zeros, "None" army
     * type, no-rush defaults, enabled ally/show-score lanes).
     */
    SSTIArmyVariableData();

    /**
     * Clones army-variable runtime payload lanes, including Set/category
     * bitfields and legacy vector/string members, from one source object.
     */
    SSTIArmyVariableData(const SSTIArmyVariableData& other);

    /**
     * Tears down set/vector/string member lanes for one army-variable payload.
     */
    ~SSTIArmyVariableData();

    /**
     * Reads the serialized army-variable payload from `archive`.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Writes the serialized army-variable payload to `archive`.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;
  };

  class SSTIArmyVariableDataTypeInfo : public scfa::RType
  {
  public:
    /**
     * Initializes base reflection state and preregisters RTTI ownership for
     * `SSTIArmyVariableData`.
     */
    SSTIArmyVariableDataTypeInfo();

    /**
     * Scalar deleting destructor thunk body for type descriptor.
     */
    ~SSTIArmyVariableDataTypeInfo() override;

    /**
     * Returns RTTI registration name literal for this payload type.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Publishes payload size and finalizes base RType initialization.
     */
    void Init() override;
  };

  /**
   * Constructs the startup `SSTIArmyVariableDataTypeInfo` object.
   */
  void register_SSTIArmyVariableDataTypeInfo();

  /**
   * Assigns one `SSTIArmyVariableData` payload from `source` into
   * `destination` and returns the destination pointer.
   */
  SSTIArmyVariableData* AssignArmyVariableData(const SSTIArmyVariableData& source, SSTIArmyVariableData* destination);
} // namespace moho
