// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/serialization/SSavedGameArmyInfo.h"

#include <typeinfo>

#include "scfa/core/utils/Global.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  moho::SSavedGameArmyInfoTypeInfo gSavedGameArmyInfoTypeInfo;

  /**
   * Constructs/preregisters RTTI metadata for `moho::SSavedGameArmyInfo`.
   */
  [[nodiscard]] scfa::RType* preregister_SSavedGameArmyInfoTypeInfo()
  {
    scfa::PreRegisterRType(typeid(moho::SSavedGameArmyInfo), &gSavedGameArmyInfoTypeInfo);
    return &gSavedGameArmyInfoTypeInfo;
  }
} // namespace

namespace moho
{
  scfa::RType* SSavedGameArmyInfo::sType = nullptr;

  scfa::RType* SSavedGameArmyInfo::StaticGetClass()
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(SSavedGameArmyInfo));
    }
    return sType;
  }

  const char* SSavedGameArmyInfoTypeInfo::GetName() const
  {
    return "SSavedGameArmyInfo";
  }

  void SSavedGameArmyInfoTypeInfo::Init()
  {
    size_ = sizeof(SSavedGameArmyInfo);
    scfa::RType::Init();
    Finish();
  }

} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_SSavedGameArmyInfoTypeInfo_ed43fe,
  preregister_SSavedGameArmyInfoTypeInfo
)

namespace moho
{
  /**
   * Inlined into `scfa::SerSaveLoadHelper<SSavedGameArmyInfo>::Deserialize`.
   */
  void SSavedGameArmyInfo::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    archive->ReadString(&mPlayerName);
  }

  /**
   * Inlined into `scfa::SerSaveLoadHelper<SSavedGameArmyInfo>::Serialize`.
   */
  void SSavedGameArmyInfo::MemberSerialize(
    scfa::WriteArchive* const archive
  )
  {
    archive->WriteString(&mPlayerName);
  }
} // namespace moho

namespace moho
{
  struct SSavedGameArmyInfoSerializer : scfa::SerSaveLoadHelper<SSavedGameArmyInfo>
  {};
} // namespace moho

namespace
{
  moho::SSavedGameArmyInfoSerializer gSSavedGameArmyInfoSerializer;
} // namespace
