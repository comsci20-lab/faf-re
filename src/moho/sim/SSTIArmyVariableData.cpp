// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "SSTIArmyVariableData.h"
#include <algorithm>
#include <cstdlib>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <new>
#include <typeinfo>

#include "scfa/core/utils/Global.h"

#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  [[nodiscard]] moho::SSTIArmyVariableDataTypeInfo& AcquireSSTIArmyVariableDataTypeInfo()
  {
    static moho::SSTIArmyVariableDataTypeInfo sInstance;
    return sInstance;
  }

  struct SSTIArmyVariableDataOwnerSlot
  {
    std::uint8_t reserved00_7F[0x80]{};
    moho::SSTIArmyVariableData variableData;
  };
} // namespace

namespace moho
{
  scfa::RType* SSTIArmyVariableData::sType = nullptr;

  /**
   * Seeds default runtime values for army variable state and constructs the
   * textual/default category lanes expected by serializer/copy callers.
   */
  SSTIArmyVariableData::SSTIArmyVariableData()
    : mIsResourceSharingEnabled(0u)
    , mIsAlly(1u)
    , mPlayerColorBgra(0u)
    , mArmyColorBgra(0u)
    , mArmyType("None")
    , mFaction(0)
    , mUseWholeMap(0u)
    , mShowScore(1u)
    , mIsOutOfGame(0u)
    , mNoRushTimer(0)
    , mNoRushRadius(100.0f)
    , mHandicapValue(1.0f)
    , mHandicapExtra(0.0f)
  {
    std::memset(&mEconomyTotals, 0, sizeof(mEconomyTotals));
    mCategoryFilterSet.ResetToEmpty(EntityCategoryHelper{});
    mArmyStart = moho::math::Vector2f(0.0f, 0.0f);
    mNoRushOffset = moho::math::Vector2f(0.0f, 0.0f);
  }

  /**
   * Clones army-variable runtime payload lanes, including Set/category bitsets
   * and legacy vector/string state, from one source object.
   */
  SSTIArmyVariableData::SSTIArmyVariableData(
    const SSTIArmyVariableData& other
  )
    : mEconomyTotals(other.mEconomyTotals)
    , mIsResourceSharingEnabled(other.mIsResourceSharingEnabled)
    , mNeutrals(other.mNeutrals)
    , mAllies(other.mAllies)
    , mEnemies(other.mEnemies)
    , mIsAlly(other.mIsAlly)
    , mValidCommandSources(other.mValidCommandSources)
    , mPlayerColorBgra(other.mPlayerColorBgra)
    , mArmyColorBgra(other.mArmyColorBgra)
    , mArmyType(other.mArmyType)
    , mFaction(other.mFaction)
    , mUseWholeMap(other.mUseWholeMap)
    , mPathPreview(other.mPathPreview)
    , mShowScore(other.mShowScore)
    , mCategoryFilterSet(other.mCategoryFilterSet)
    , mIsOutOfGame(other.mIsOutOfGame)
    , mArmyStart(other.mArmyStart)
    , mNoRushTimer(other.mNoRushTimer)
    , mNoRushRadius(other.mNoRushRadius)
    , mNoRushOffset(other.mNoRushOffset)
    , mHandicapValue(other.mHandicapValue)
    , mHandicapExtra(other.mHandicapExtra)
  {}

  /**
   * Tears down set/vector/string member lanes for one army-variable payload.
   */
  SSTIArmyVariableData::~SSTIArmyVariableData() = default;

  void SSTIArmyVariableData::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (archive == nullptr) {
      return;
    }

    const scfa::RRef ownerRef{};

    archive->Read(scfa::RTypeOf<decltype(mEconomyTotals)>(), &mEconomyTotals, ownerRef);

    bool boolValue = false;
    archive->ReadBool(&boolValue);
    mIsResourceSharingEnabled = boolValue ? 1u : 0u;

    archive->Read(scfa::RTypeOf<decltype(mNeutrals)>(), &mNeutrals, ownerRef);
    archive->Read(scfa::RTypeOf<decltype(mAllies)>(), &mAllies, ownerRef);
    archive->Read(scfa::RTypeOf<decltype(mEnemies)>(), &mEnemies, ownerRef);

    archive->ReadBool(&boolValue);
    mIsAlly = boolValue ? 1u : 0u;

    archive->Read(scfa::RTypeOf<decltype(mValidCommandSources)>(), &mValidCommandSources, ownerRef);

    archive->ReadUInt(&mPlayerColorBgra);
    archive->ReadUInt(&mArmyColorBgra);
    archive->ReadString(&mArmyType);
    archive->ReadInt(&mFaction);

    archive->ReadBool(&boolValue);
    mUseWholeMap = boolValue ? 1u : 0u;

    archive->ReadBool(&boolValue);
    mShowScore = boolValue ? 1u : 0u;

    archive->Read(scfa::RTypeOf<decltype(mCategoryFilterSet)>(), &mCategoryFilterSet, ownerRef);

    archive->ReadBool(&boolValue);
    mIsOutOfGame = boolValue ? 1u : 0u;

    archive->Read(scfa::RTypeOf<decltype(mArmyStart)>(), &mArmyStart, ownerRef);
    archive->ReadInt(&mNoRushTimer);
    archive->ReadFloat(&mNoRushRadius);
    archive->Read(scfa::RTypeOf<decltype(mNoRushOffset)>(), &mNoRushOffset, ownerRef);
    archive->ReadFloat(&mHandicapValue);
    archive->ReadFloat(&mHandicapExtra);
  }

  void SSTIArmyVariableData::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (archive == nullptr) {
      return;
    }

    const scfa::RRef ownerRef{};

    archive->Write(scfa::RTypeOf<decltype(mEconomyTotals)>(), &mEconomyTotals, ownerRef);
    archive->WriteBool(mIsResourceSharingEnabled != 0u);

    archive->Write(scfa::RTypeOf<decltype(mNeutrals)>(), &mNeutrals, ownerRef);
    archive->Write(scfa::RTypeOf<decltype(mAllies)>(), &mAllies, ownerRef);
    archive->Write(scfa::RTypeOf<decltype(mEnemies)>(), &mEnemies, ownerRef);

    archive->WriteBool(mIsAlly != 0u);
    archive->Write(scfa::RTypeOf<decltype(mValidCommandSources)>(), &mValidCommandSources, ownerRef);

    archive->WriteUInt(mPlayerColorBgra);
    archive->WriteUInt(mArmyColorBgra);
    archive->WriteString(const_cast<fa::string*>(&mArmyType));
    archive->WriteInt(mFaction);
    archive->WriteBool(mUseWholeMap != 0u);
    archive->WriteBool(mShowScore != 0u);

    archive->Write(scfa::RTypeOf<decltype(mCategoryFilterSet)>(), &mCategoryFilterSet, ownerRef);

    archive->WriteBool(mIsOutOfGame != 0u);
    archive->Write(scfa::RTypeOf<decltype(mArmyStart)>(), &mArmyStart, ownerRef);
    archive->WriteInt(mNoRushTimer);
    archive->WriteFloat(mNoRushRadius);
    archive->Write(scfa::RTypeOf<decltype(mNoRushOffset)>(), &mNoRushOffset, ownerRef);
    archive->WriteFloat(mHandicapValue);
    archive->WriteFloat(mHandicapExtra);
  }

  SSTIArmyVariableDataTypeInfo::SSTIArmyVariableDataTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SSTIArmyVariableData), this);
  }

  SSTIArmyVariableDataTypeInfo::~SSTIArmyVariableDataTypeInfo() = default;

  const char* SSTIArmyVariableDataTypeInfo::GetName() const
  {
    return "SSTIArmyVariableData";
  }

  void SSTIArmyVariableDataTypeInfo::Init()
  {
    size_ = sizeof(SSTIArmyVariableData);
    scfa::RType::Init();
    Finish();
  }

  /**
   * Constructs the startup `SSTIArmyVariableDataTypeInfo` object.
   */
  void register_SSTIArmyVariableDataTypeInfo()
  {
    (void)AcquireSSTIArmyVariableDataTypeInfo();
  }

  /**
   * Assigns one `SSTIArmyVariableData` payload from `source` into `destination` and returns the destination pointer.
   * Used by `CArmyImpl::CopyArmyVariableData` to publish the sim army state.
   */
  SSTIArmyVariableData* AssignArmyVariableData(
    const SSTIArmyVariableData& source,
    SSTIArmyVariableData* const destination
  )
  {
    if (destination == nullptr) {
      return nullptr;
    }

    *destination = source;
    return destination;
  }
} // namespace moho

namespace
{
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SSTIArmyVariableDataTypeInfo_275369,
  moho::register_SSTIArmyVariableDataTypeInfo
)

namespace moho
{
  struct SSTIArmyVariableDataSerializer : scfa::SerSaveLoadHelper<SSTIArmyVariableData>
  {};
} // namespace moho

namespace
{
  moho::SSTIArmyVariableDataSerializer gSSTIArmyVariableDataSerializer;
} // namespace
