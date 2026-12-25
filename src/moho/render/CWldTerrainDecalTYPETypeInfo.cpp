// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/CWldTerrainDecalTYPETypeInfo.h"

#include <typeinfo>

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
} // namespace

namespace moho
{
  /**
   * Constructs the static descriptor on first call; the constructor is what performs the `PreRegisterRType`, so one
   * construction is the whole registration.
   */
  scfa::REnumType* preregister_CWldTerrainDecalTYPETypeInfo()
  {
    static moho::CWldTerrainDecalTYPETypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Preregisters the reflected `EWldTerrainDecalType` enum metadata.
   */
  CWldTerrainDecalTYPETypeInfo::CWldTerrainDecalTYPETypeInfo()
  {
    scfa::PreRegisterRType(typeid(EWldTerrainDecalType), this);
  }

  CWldTerrainDecalTYPETypeInfo::~CWldTerrainDecalTYPETypeInfo() = default;

  const char* CWldTerrainDecalTYPETypeInfo::GetName() const
  {
    return "CWldTerrainDecal::TYPE";
  }

  void CWldTerrainDecalTYPETypeInfo::Init()
  {
    size_ = sizeof(EWldTerrainDecalType);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void CWldTerrainDecalTYPETypeInfo::AddEnums()
  {
    mPrefix = "CWldTerrainDecal::TYPE_";

    AddEnum(StripPrefix("CWldTerrainDecal::TYPE_UNDEFINED"), static_cast<int>(WldTerrainDecalType_Undefined));
    AddEnum(StripPrefix("CWldTerrainDecal::TYPE_ALBEDO"), static_cast<int>(WldTerrainDecalType_Albedo));
    AddEnum(StripPrefix("CWldTerrainDecal::TYPE_NORMALS"), static_cast<int>(WldTerrainDecalType_Normals));
    AddEnum(StripPrefix("CWldTerrainDecal::TYPE_WATER_MASK"), static_cast<int>(WldTerrainDecalType_WaterMask));
    AddEnum(StripPrefix("CWldTerrainDecal::TYPE_WATER_ALBEDO"), static_cast<int>(WldTerrainDecalType_WaterAlbedo));
    AddEnum(StripPrefix("CWldTerrainDecal::TYPE_WATER_NORMALS"), static_cast<int>(WldTerrainDecalType_WaterNormals));
    AddEnum(StripPrefix("CWldTerrainDecal::TYPE_GLOW"), static_cast<int>(WldTerrainDecalType_Glow));
    AddEnum(StripPrefix("CWldTerrainDecal::TYPE_NORMALS_ALPHA"), static_cast<int>(WldTerrainDecalType_NormalsAlpha));
    AddEnum(StripPrefix("CWldTerrainDecal::TYPE_GLOW_MASK"), static_cast<int>(WldTerrainDecalType_GlowMask));
    AddEnum(StripPrefix("CWldTerrainDecal::TYPE_ALBEDOXP"), static_cast<int>(WldTerrainDecalType_AlbedoXp));
    AddEnum(StripPrefix("CWldTerrainDecal::TYPE_FORCE_DWORD"), static_cast<int>(WldTerrainDecalType_ForceDword));
  }
} // namespace moho

// Phase-1 pre-registration: no consumer resolves `CWldTerrainDecal::TYPE`
// through scfa::LookupRType yet - CWldTerrainDecal itself maps type names via
// its own sTypeDesc table. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_CWldTerrainDecalTYPETypeInfo_89c8a0,
  moho::preregister_CWldTerrainDecalTYPETypeInfo
)
