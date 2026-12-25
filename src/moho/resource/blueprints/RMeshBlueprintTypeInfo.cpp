// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "RMeshBlueprintTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "legacy/containers/Vector.h"
#include "moho/resource/blueprints/RBlueprint.h"
#include "moho/resource/blueprints/RMeshBlueprint.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::RMeshBlueprintTypeInfo;

  [[nodiscard]] TypeInfo& AcquireRMeshBlueprintTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  struct RMeshBlueprintTypeInfoBootstrap
  {
    RMeshBlueprintTypeInfoBootstrap()
    {
      (void)moho::register_RMeshBlueprintTypeInfo();
    }
  };

  RMeshBlueprintTypeInfoBootstrap gRMeshBlueprintTypeInfoBootstrap;
} // namespace

namespace moho
{
  RMeshBlueprintTypeInfo::RMeshBlueprintTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(RMeshBlueprint), this);
  }

  RMeshBlueprintTypeInfo::~RMeshBlueprintTypeInfo() = default;

  const char* RMeshBlueprintTypeInfo::GetName() const
  {
    return "RMeshBlueprint";
  }

  /**
   * Adds `RBlueprint` as the reflected base class lane.
   */
  void RMeshBlueprintTypeInfo::AddBaseRBlueprint(
    scfa::RType* const typeInfo
  )
  {
    scfa::AddReflectedBase<moho::RBlueprint>(typeInfo);
  }

  /**
   * Registers mesh-blueprint field descriptors and descriptions.
   */
  void RMeshBlueprintTypeInfo::AddFields(
    scfa::RType* const typeInfo
  )
  {
    scfa::RField* const lodsField =
      typeInfo->AddField<fa::vector<moho::RMeshBlueprintLOD>>("LODs", offsetof(RMeshBlueprint, mLods));
    lodsField->mFlags = 3;
    lodsField->mDesc = "List of LOD info";
    typeInfo->AddField<float>(
      "IconFadeInZoom",
      offsetof(RMeshBlueprint, mIconFadeInZoom),
      3,
      "Zoom level at which to start fading in the strategic icon"
    );
    typeInfo->AddField<float>(
      "SortOrder", offsetof(RMeshBlueprint, mSortOrder), 3, "Sort order of mesh we render smallest to largest"
    );
    typeInfo->AddField<float>("UniformScale", offsetof(RMeshBlueprint, mUniformScale), 3, "Uniform scale factor");
    typeInfo->AddField<bool>(
      "StraddleWater", offsetof(RMeshBlueprint, mStraddleWater), 3, "Render both above and below the water."
    );
  }

  /**
   * Sets `RMeshBlueprint` size, registers `RBlueprint` base metadata, and
   * publishes mesh-blueprint fields.
   */
  void RMeshBlueprintTypeInfo::Init()
  {
    size_ = sizeof(RMeshBlueprint);
    AddBaseRBlueprint(this);
    scfa::RType::Init();
    AddFields(this);
    Finish();
  }

  void register_RMeshBlueprintTypeInfo()
  {
    (void)AcquireRMeshBlueprintTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_RMeshBlueprintTypeInfo_55474b,
  moho::register_RMeshBlueprintTypeInfo
)
