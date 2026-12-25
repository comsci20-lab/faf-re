// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/ESpecialFileTypeTypeInfo.h"

#include <utility>
#include <cstdlib>
#include <cstdint>
#include <new>
#include <typeinfo>
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  bool gESpecialFileTypeTypeInfoPreregistered = false;

  [[nodiscard]] moho::ESpecialFileTypeTypeInfo* AcquireESpecialFileTypeTypeInfo()
  {
    static moho::ESpecialFileTypeTypeInfo sInstance;
    return &sInstance;
  }
} // namespace

namespace moho
{
  ESpecialFileTypeTypeInfo::~ESpecialFileTypeTypeInfo() = default;

  const char* ESpecialFileTypeTypeInfo::GetName() const
  {
    return "ESpecialFileType";
  }

  void ESpecialFileTypeTypeInfo::Init()
  {
    size_ = sizeof(ESpecialFileType);
    scfa::RType::Init();
    AddEnums(this);
    Finish();
  }

  void ESpecialFileTypeTypeInfo::AddEnums(
    scfa::REnumType* const typeInfo
  )
  {
    typeInfo->mPrefix = "SFT_";
    typeInfo->AddEnum(typeInfo->StripPrefix("SFT_SaveGame"), std::to_underlying(SaveGame));
    typeInfo->AddEnum(typeInfo->StripPrefix("SFT_Replay"), std::to_underlying(Replay));
    typeInfo->AddEnum(typeInfo->StripPrefix("SFT_CampaignSave"), std::to_underlying(CampaignSave));
  }

  scfa::REnumType* preregister_ESpecialFileTypeTypeInfo()
  {
    auto* const typeInfo = AcquireESpecialFileTypeTypeInfo();
    if (!gESpecialFileTypeTypeInfoPreregistered) {
      scfa::PreRegisterRType(typeid(ESpecialFileType), typeInfo);
      gESpecialFileTypeTypeInfoPreregistered = true;
    }
    return typeInfo;
  }

  void register_ESpecialFileTypeTypeInfo()
  {
    (void)preregister_ESpecialFileTypeTypeInfo();
  }
} // namespace moho

namespace
{
  struct ESpecialFileTypeTypeInfoBootstrap
  {
    ESpecialFileTypeTypeInfoBootstrap()
    {
      (void)moho::register_ESpecialFileTypeTypeInfo();
    }
  };

  [[maybe_unused]] ESpecialFileTypeTypeInfoBootstrap gESpecialFileTypeTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_ESpecialFileTypeTypeInfo_fc1ecc,
  moho::register_ESpecialFileTypeTypeInfo
)

SCFA_PREREGISTER_INIT(
  preregister_ESpecialFileTypeTypeInfo_fc1ecc,
  moho::preregister_ESpecialFileTypeTypeInfo
)
