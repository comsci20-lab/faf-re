// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/serialization/SSavedGameHeader.h"

#include <stdexcept>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "moho/serialization/SSavedGameArmyInfoVectorReflection.h"
#include "scfa/core/utils/Global.h"
#include "moho/misc/LaunchInfoBase.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  [[nodiscard]] const scfa::RRef& NullOwnerRef()
  {
    static const scfa::RRef kNullOwner{nullptr, nullptr};
    return kNullOwner;
  }

  moho::SSavedGameHeaderTypeInfo gSavedGameHeaderTypeInfo;

  /**
   * Constructs/preregisters RTTI metadata for `moho::SSavedGameHeader`.
   */
  [[nodiscard]] scfa::RType* preregister_SSavedGameHeaderTypeInfo()
  {
    scfa::PreRegisterRType(typeid(moho::SSavedGameHeader), &gSavedGameHeaderTypeInfo);
    return &gSavedGameHeaderTypeInfo;
  }
} // namespace

namespace moho
{
  scfa::RType* SSavedGameHeader::sType = nullptr;

  scfa::RType* SSavedGameHeader::StaticGetClass()
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(SSavedGameHeader));
    }
    return sType;
  }

  /**
   * Initializes header defaults (`mVersion = 0x14`) and clears payload fields.
   */
  SSavedGameHeader::SSavedGameHeader()
    : mVersion(0x14)
    , mMapName()
    , mFocusArmy(0)
    , mArmyInfo()
    , mScenarioInfoText()
    , mLaunchInfo()
  {}

  SSavedGameHeader::SSavedGameHeader(
    const SSavedGameHeader& other
  )
    : mVersion(other.mVersion)
    , mMapName(other.mMapName)
    , mFocusArmy(other.mFocusArmy)
    , mArmyInfo(other.mArmyInfo)
    , mScenarioInfoText(other.mScenarioInfoText)
    , mLaunchInfo()
  {
    mLaunchInfo = other.mLaunchInfo;
  }

  SSavedGameHeader& SSavedGameHeader::operator=(
    const SSavedGameHeader& other
  )
  {
    if (this == &other) {
      return *this;
    }

    mVersion = other.mVersion;
    mMapName = other.mMapName;
    mFocusArmy = other.mFocusArmy;
    mArmyInfo = other.mArmyInfo;
    mScenarioInfoText = other.mScenarioInfoText;
    mLaunchInfo = other.mLaunchInfo;
    return *this;
  }

  /**
   * Releases launch-info shared handle and clears owned fields.
   */
  SSavedGameHeader::~SSavedGameHeader()
  {
    mLaunchInfo.reset();
  }

  const char* SSavedGameHeaderTypeInfo::GetName() const
  {
    return "SSavedGameHeader";
  }

  void SSavedGameHeaderTypeInfo::Init()
  {
    size_ = sizeof(SSavedGameHeader);
    scfa::RType::Init();
    scfa::RType::Version(3);
    Finish();
  }

} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_SSavedGameHeaderTypeInfo_84f4eb,
  preregister_SSavedGameHeaderTypeInfo
)

namespace moho
{
  /**
   * Loads SSavedGameHeader payload fields and shared LaunchInfoBase pointer. Single caller, which is why this body is a
   * free function rather than the field-bound callback itself.
   */
  void SSavedGameHeader::MemberDeserialize(
    scfa::ReadArchive* const archive,
    const int version,
    const scfa::RRef&
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    if (version < 3) {
      throw std::runtime_error("WrongVersion");
    }

    archive->ReadInt(&mVersion);
    archive->ReadString(&mMapName);
    archive->ReadInt(&mFocusArmy);
    archive->Read(scfa::ResolveSavedGameArmyInfoVectorType(), &mArmyInfo, NullOwnerRef());
    archive->ReadString(&mScenarioInfoText);
    archive->ReadPointerShared(&mLaunchInfo, &NullOwnerRef());
  }

  /**
   * Saves SSavedGameHeader payload fields and LaunchInfoBase shared pointer lane.
   */
  void SSavedGameHeader::MemberSerialize(
    scfa::WriteArchive* const archive,
    const int version,
    const scfa::RRef&
  ) const
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    if (version < 3) {
      throw std::runtime_error("WrongVersion");
    }

    archive->WriteInt(mVersion);
    archive->WriteString(const_cast<fa::string*>(&mMapName));
    archive->WriteInt(mFocusArmy);
    archive->Write(scfa::ResolveSavedGameArmyInfoVectorType(), &mArmyInfo, NullOwnerRef());
    archive->WriteString(const_cast<fa::string*>(&mScenarioInfoText));

    scfa::RRef launchInfoRef{};
    scfa::RRef_LaunchInfoBase(&launchInfoRef, mLaunchInfo.get());
    scfa::WriteRawPointer(archive, launchInfoRef, scfa::TrackedPointerState::Shared, NullOwnerRef());
  }
} // namespace moho

namespace moho
{
  struct SSavedGameHeaderSerializer : scfa::SerSaveLoadHelper<SSavedGameHeader>
  {};
} // namespace moho

namespace
{
  moho::SSavedGameHeaderSerializer gSSavedGameHeaderSerializer;
} // namespace
