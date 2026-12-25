// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/command/SSTICommandVariableData.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/utils/Global.h"
#include "moho/command/SSTICommandIssueData.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  class SSTICommandVariableDataTypeInfo final : public scfa::RType
  {
  public:
    [[nodiscard]] const char* GetName() const override
    {
      return "SSTICommandVariableData";
    }

    void Init() override
    {
      size_ = sizeof(moho::SSTICommandVariableData);
      scfa::RType::Init();
      Finish();
    }
  };

  struct SSTICommandVariableDataSlot
  {
    std::uint32_t mHeaderWord0 = 0;
    std::uint32_t mHeaderWord1 = 0;
    moho::SSTICommandVariableData mVariableData{};
  };

  static_assert(
    sizeof(SSTICommandVariableDataSlot) >= (sizeof(moho::SSTICommandVariableData) + 0x08),
    "SSTICommandVariableDataSlot must include 8-byte slot header plus variable payload"
  );

} // namespace

// Constructs/preregisters RTTI metadata for `SSTICommandVariableData`. Must be
// defined in namespace `moho`: the SCFA_PREREGISTER_INIT thunk at the bottom of
// this file references `moho::preregister_...`. When b3ed371f's lane cleanup
// left the definition inside the anonymous namespace above, the reference went
// unresolved (LNK2019) and /FORCE resolved it to zero, so the CRT init-table
// walk jumped to imagebase+0 and killed the process during static init.
namespace moho
{
  scfa::RType* preregister_SSTICommandVariableDataTypeInfo()
  {
    static SSTICommandVariableDataTypeInfo typeInfo;
    scfa::PreRegisterRType(typeid(moho::SSTICommandVariableData), &typeInfo);
    return &typeInfo;
  }
} // namespace moho

namespace moho
{
  scfa::RType* SSTICommandVariableData::sType = nullptr;

  /**
   * Initializes variable-command payload lanes to an empty/default state
   * (`UNITCOMMAND_None`, no targets, empty vectors, and unset count limits).
   */
  SSTICommandVariableData::SSTICommandVariableData()
    : mEntIds{}
    , mCmdType(EUnitCommandType::UNITCOMMAND_None)
    , mTarget1{}
    , mTarget2{}
    , v14(0)
    , mCells{}
    , mMaxCount(-1)
    , mCount(-1)
    , v23(0)
  {
    mTarget1.mType = EAiTargetType::AITARGET_None;
    mTarget1.mEnt = static_cast<EntId>(0xF0000000u);
    mTarget1.mPos = moho::math::Vector3f::Zero();

    mTarget2.mType = EAiTargetType::AITARGET_None;
    mTarget2.mEnt = static_cast<EntId>(0xF0000000u);
    mTarget2.mPos = moho::math::Vector3f::Zero();
  }

  /**
   * Copy-constructs the full command-variable payload including target lanes
   * and variable cell vector storage.
   */
  SSTICommandVariableData::SSTICommandVariableData(
    const SSTICommandVariableData& other
  )
    : mEntIds(other.mEntIds)
    , mCmdType(other.mCmdType)
    , mTarget1(other.mTarget1)
    , mTarget2(other.mTarget2)
    , v14(other.v14)
    , mCells(other.mCells)
    , mMaxCount(other.mMaxCount)
    , mCount(other.mCount)
    , v23(other.v23)
  {}

  /**
   * Initializes variable command payload lanes from one issue payload lane.
   */
  SSTICommandVariableData::SSTICommandVariableData(
    const SSTICommandIssueData& issueData
  )
    : mEntIds{}
    , mCmdType(issueData.mCommandType)
    , mTarget1(issueData.mTarget)
    , mTarget2(issueData.mTarget2)
    , v14(issueData.unk38)
    , mCells{}
    , mMaxCount(issueData.unk70)
    , mCount(issueData.unk74)
    , v23(0)
  {
    mCells.clear();
    mCells.reserve(issueData.mCells.Size());
    for (std::size_t i = 0; i < issueData.mCells.Size(); ++i) {
      mCells.push_back(issueData.mCells[i]);
    }
  }

  /**
   * Releases command payload vectors (`mCells`, `mEntIds`) and restores their
   * inline-storage lanes.
   */
  SSTICommandVariableData::~SSTICommandVariableData() = default;

  void SSTICommandVariableData::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (!archive) {
      return;
    }

    const scfa::RRef ownerRef{};

    scfa::RType* const entIdVectorType = scfa::RTypeOf<scfa::fastvector<moho::EntId>>();
    SCFA_ASSERT(entIdVectorType != nullptr);
    archive->Read(entIdVectorType, &mEntIds, ownerRef);

    scfa::RType* const unitCommandType = scfa::RTypeOf<moho::EUnitCommandType>();
    SCFA_ASSERT(unitCommandType != nullptr);
    archive->Read(unitCommandType, &mCmdType, ownerRef);

    scfa::RType* const targetType = scfa::RTypeOf<moho::SSTITarget>();
    SCFA_ASSERT(targetType != nullptr);
    archive->Read(targetType, &mTarget1, ownerRef);
    archive->Read(targetType, &mTarget2, ownerRef);

    scfa::RType* const cellVectorType = scfa::RTypeOf<scfa::fastvector<moho::SOCellPos>>();
    SCFA_ASSERT(cellVectorType != nullptr);
    archive->Read(cellVectorType, &mCells, ownerRef);

    archive->ReadInt(&mMaxCount);
    archive->ReadInt(&mCount);
    archive->ReadUInt(&v23);
  }

  void SSTICommandVariableData::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (!archive) {
      return;
    }

    const scfa::RRef ownerRef{};

    scfa::RType* const entIdVectorType = scfa::RTypeOf<scfa::fastvector<moho::EntId>>();
    SCFA_ASSERT(entIdVectorType != nullptr);
    archive->Write(entIdVectorType, &mEntIds, ownerRef);

    scfa::RType* const unitCommandType = scfa::RTypeOf<moho::EUnitCommandType>();
    SCFA_ASSERT(unitCommandType != nullptr);
    archive->Write(unitCommandType, &mCmdType, ownerRef);

    scfa::RType* const targetType = scfa::RTypeOf<moho::SSTITarget>();
    SCFA_ASSERT(targetType != nullptr);
    archive->Write(targetType, &mTarget1, ownerRef);
    archive->Write(targetType, &mTarget2, ownerRef);

    scfa::RType* const cellVectorType = scfa::RTypeOf<scfa::fastvector<moho::SOCellPos>>();
    SCFA_ASSERT(cellVectorType != nullptr);
    archive->Write(cellVectorType, &mCells, ownerRef);

    archive->WriteInt(mMaxCount);
    archive->WriteInt(mCount);
    archive->WriteUInt(v23);
  }

  /**
   * Returns whether `commandType` is one of the movement/engagement command families that keep a unit's navigation busy
   * (see the header).
   */
  bool IsSpeedThroughBusyCommandType(
    const EUnitCommandType commandType
  ) noexcept
  {
    switch (commandType) {
    case EUnitCommandType::UNITCOMMAND_Move:
    case EUnitCommandType::UNITCOMMAND_Attack:
    case EUnitCommandType::UNITCOMMAND_Patrol:
    case EUnitCommandType::UNITCOMMAND_FormMove:
    case EUnitCommandType::UNITCOMMAND_FormAttack:
    case EUnitCommandType::UNITCOMMAND_FormPatrol:
    case EUnitCommandType::UNITCOMMAND_Guard:
      return true;
    default:
      return false;
    }
  }
} // namespace moho

namespace
{
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_SSTICommandVariableDataTypeInfo_2a172c,
  moho::preregister_SSTICommandVariableDataTypeInfo
)

namespace moho
{
  struct SSTICommandVariableDataSerializer : scfa::SerSaveLoadHelper<SSTICommandVariableData>
  {};
} // namespace moho

namespace
{
  moho::SSTICommandVariableDataSerializer gSSTICommandVariableDataSerializer;
} // namespace
