// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/ID3DTextureSheetTypeInfo.h"

#include <typeinfo>

#include "moho/render/ID3DTextureSheet.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::ID3DTextureSheetTypeInfo& AcquireID3DTextureSheetTypeInfo()
  {
    static moho::ID3DTextureSheetTypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  ID3DTextureSheetTypeInfo::ID3DTextureSheetTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(ID3DTextureSheet), this);
  }

  ID3DTextureSheetTypeInfo::~ID3DTextureSheetTypeInfo() = default;

  const char* ID3DTextureSheetTypeInfo::GetName() const
  {
    return "ID3DTextureSheet";
  }

  void ID3DTextureSheetTypeInfo::Init()
  {
    size_ = sizeof(ID3DTextureSheet);
    scfa::RType::Init();
    Finish();
  }

  /**
   * Constructs the process-global `ID3DTextureSheetTypeInfo` object.
   */
  void register_ID3DTextureSheetTypeInfo()
  {
    (void)AcquireID3DTextureSheetTypeInfo();
  }
} // namespace moho

namespace
{
  struct ID3DTextureSheetTypeInfoBootstrap
  {
    ID3DTextureSheetTypeInfoBootstrap()
    {
      moho::register_ID3DTextureSheetTypeInfo();
    }
  };

  [[maybe_unused]] ID3DTextureSheetTypeInfoBootstrap gID3DTextureSheetTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_ID3DTextureSheetTypeInfo_d04b8a,
  moho::register_ID3DTextureSheetTypeInfo
)
