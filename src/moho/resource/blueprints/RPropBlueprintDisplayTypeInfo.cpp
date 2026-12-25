// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "RPropBlueprintDisplayTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/resource/RResId.h"
#include "moho/resource/blueprints/RPropBlueprint.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::RPropBlueprintDisplayTypeInfo;

  [[nodiscard]] TypeInfo& AcquireRPropBlueprintDisplayTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  struct RPropBlueprintDisplayTypeInfoBootstrap
  {
    RPropBlueprintDisplayTypeInfoBootstrap()
    {
      (void)moho::register_RPropBlueprintDisplayTypeInfo();
    }
  };

  RPropBlueprintDisplayTypeInfoBootstrap gRPropBlueprintDisplayTypeInfoBootstrap;
} // namespace

namespace moho
{
  RPropBlueprintDisplayTypeInfo::RPropBlueprintDisplayTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(RPropBlueprintDisplay), this);
  }

  RPropBlueprintDisplayTypeInfo::~RPropBlueprintDisplayTypeInfo() = default;

  const char* RPropBlueprintDisplayTypeInfo::GetName() const
  {
    return "RPropBlueprintDisplay";
  }

  /**
   * Sets `RPropBlueprintDisplay` size and publishes display field metadata.
   */
  void RPropBlueprintDisplayTypeInfo::Init()
  {
    size_ = sizeof(RPropBlueprintDisplay);
    scfa::RType::Init();
    AddField<moho::RResId>(
      "MeshBlueprint",
      offsetof(RPropBlueprintDisplay, MeshBlueprint),
      3,
      "Name of mesh blueprint to use. Leave blank to use default mesh."
    );
    AddField<float>("UniformScale", offsetof(RPropBlueprintDisplay, UniformScale), 3, "Uniform scale to apply to mesh");
    Finish();
  }

  void register_RPropBlueprintDisplayTypeInfo()
  {
    (void)AcquireRPropBlueprintDisplayTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_RPropBlueprintDisplayTypeInfo_882cea,
  moho::register_RPropBlueprintDisplayTypeInfo
)
