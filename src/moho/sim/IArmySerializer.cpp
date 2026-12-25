// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/IArmySerializer.h"

#include <cstdint>
#include <limits>
#include <typeinfo>

#include "moho/sim/IArmy.h"
#include "moho/sim/IArmyTypeInfo.h"
#include "moho/sim/EAllianceTypeInfo.h"
#include "moho/sim/SSTIArmyConstantData.h"
#include "moho/sim/SSTIArmyVariableData.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  class SSTIArmyConstantDataTypeInfo final : public scfa::RType
  {
  public:
    [[nodiscard]] const char* GetName() const override
    {
      return "SSTIArmyConstantData";
    }

    void Init() override
    {
      size_ = sizeof(moho::SSTIArmyConstantData);
      scfa::RType::Init();
      Finish();
    }
  };

  scfa::RType* gSSTIArmyConstantDataType = nullptr;

  [[nodiscard]] scfa::RType* ResolveSSTIArmyConstantDataType()
  {
    if (!gSSTIArmyConstantDataType) {
      gSSTIArmyConstantDataType = scfa::LookupRType(typeid(moho::SSTIArmyConstantData));
      if (!gSSTIArmyConstantDataType) {
        gSSTIArmyConstantDataType = moho::preregister_SSTIArmyConstantDataTypeInfo();
      }
    }
    return gSSTIArmyConstantDataType;
  }

} // namespace

namespace moho
{
  /**
   * Constructs/preregisters RTTI metadata for `SSTIArmyConstantData`.
   */
  scfa::RType* preregister_SSTIArmyConstantDataTypeInfo()
  {
    static SSTIArmyConstantDataTypeInfo typeInfo;
    scfa::PreRegisterRType(typeid(SSTIArmyConstantData), &typeInfo);
    return &typeInfo;
  }

  void IArmy::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (!archive) {
      return;
    }

    const scfa::RType* const constantType = ResolveSSTIArmyConstantDataType();
    const scfa::RType* const variableType = scfa::RTypeOf<moho::SSTIArmyVariableData>();
    SCFA_ASSERT(constantType != nullptr);
    SCFA_ASSERT(variableType != nullptr);

    scfa::RRef constantOwnerRef{};
    archive->Read(constantType, &mConstDat, constantOwnerRef);

    scfa::RRef variableOwnerRef{};
    archive->Read(variableType, &mVarDat, variableOwnerRef);
  }

  void IArmy::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (!archive) {
      return;
    }

    const scfa::RType* const constantType = ResolveSSTIArmyConstantDataType();
    const scfa::RType* const variableType = scfa::RTypeOf<moho::SSTIArmyVariableData>();
    SCFA_ASSERT(constantType != nullptr);
    SCFA_ASSERT(variableType != nullptr);

    scfa::RRef constantOwnerRef{};
    archive->Write(constantType, &mConstDat, constantOwnerRef);

    scfa::RRef variableOwnerRef{};
    archive->Write(variableType, &mVarDat, variableOwnerRef);
  }

  /**
   * Resolves alliance relation against `other` using the neutral/ally/enemy
   * relation bitsets, defaulting to neutral.
   */
  EAlliance IArmy::GetAllianceWith(
    const IArmy* const other
  ) const
  {
    if (!other) {
      return ALLIANCE_Neutral;
    }

    if (mConstDat.mArmyIndex == other->mConstDat.mArmyIndex) {
      return ALLIANCE_Ally;
    }

    const std::uint32_t otherArmyIndex = static_cast<std::uint32_t>(other->mConstDat.mArmyIndex);
    if (mVarDat.mNeutrals.Contains(otherArmyIndex)) {
      return ALLIANCE_Neutral;
    }
    if (mVarDat.mAllies.Contains(otherArmyIndex)) {
      return ALLIANCE_Ally;
    }
    if (mVarDat.mEnemies.Contains(otherArmyIndex)) {
      return ALLIANCE_Enemy;
    }

    return ALLIANCE_Neutral;
  }

  /**
   * Returns whether `armyIndex` is present in the enemy relation bitset.
   */
  bool IArmy::IsEnemy(
    const std::uint32_t armyIndex
  ) const
  {
    if (armyIndex == std::numeric_limits<std::uint32_t>::max()) {
      return false;
    }

    return mVarDat.mEnemies.Contains(armyIndex);
  }

  bool IArmy::IsCivilian() const
  {
    return mConstDat.mIsCivilian != 0u;
  }

} // namespace moho

namespace
{
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_SSTIArmyConstantDataTypeInfo_ce637e,
  moho::preregister_SSTIArmyConstantDataTypeInfo
)

namespace moho
{
  struct IArmySerializer : scfa::SerSaveLoadHelper<IArmy>
  {};
} // namespace moho

namespace
{
  moho::IArmySerializer gIArmySerializer;
} // namespace
