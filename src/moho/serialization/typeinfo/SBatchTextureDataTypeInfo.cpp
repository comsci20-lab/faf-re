// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/serialization/typeinfo/SBatchTextureDataTypeInfo.h"

#include <typeinfo>

#include "moho/render/textures/SBatchTextureData.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  moho::SBatchTextureDataTypeInfo gSBatchTextureDataTypeInfo;
} // namespace

namespace moho
{
  SBatchTextureDataTypeInfo::SBatchTextureDataTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SBatchTextureData), this);
  }

  SBatchTextureDataTypeInfo::~SBatchTextureDataTypeInfo()
  {
    fields_ = {};
    bases_ = {};
  }

  const char* SBatchTextureDataTypeInfo::GetName() const
  {
    return "SBatchTextureData";
  }

  void SBatchTextureDataTypeInfo::Init()
  {
    size_ = sizeof(SBatchTextureData);
    scfa::RType::Init();
    Finish();
  }

  void register_SBatchTextureDataTypeInfo()
  {
    (void)gSBatchTextureDataTypeInfo;
  }
} // namespace moho

namespace
{
  struct SBatchTextureDataTypeInfoBootstrap
  {
    SBatchTextureDataTypeInfoBootstrap()
    {
      moho::register_SBatchTextureDataTypeInfo();
    }
  };

  SBatchTextureDataTypeInfoBootstrap gSBatchTextureDataTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SBatchTextureDataTypeInfo_a65318,
  moho::register_SBatchTextureDataTypeInfo
)
