// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/entity/ELayerTypeInfo.h"

#include <cstdint>
#include <typeinfo>
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  bool gELayerTypeInfoPreregistered = false;

  [[nodiscard]] moho::ELayerTypeInfo* AcquireELayerTypeInfo()
  {
    static moho::ELayerTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Default-constructs the `scfa::SerHelperBase` base (which self-links this
   * helper onto the process-global pending-helper list) and binds the load/save
   * callback fields; `Init()` is dispatched later, from
   * `scfa::SerHelperBase::InitNewHelpers`.
   *
   * Previously modeled in this file as a hand-rolled
   * `{ void* mVtable; SerHelperBase* mHelperNext, mHelperPrev; ... }` POD plus
   * manual `InitializeSerializerNode`/`UnlinkSerializerNode` splicing and an
   * eager `register_ELayerPrimitiveSerializer()` bootstrap call -- none of
   * which the real binary does; `SerHelperBase`'s own ctor performs the real
   * self-registration onto the pending-helper list.
   *
   * A second -- a separate, still-unrecovered template family, not modeled
   * here.
   */
  scfa::PrimitiveSerHelper<moho::ELayer, int> gELayerPrimitiveSerializer;
} // namespace

namespace moho
{
  ELayerTypeInfo::~ELayerTypeInfo() = default;

  const char* ELayerTypeInfo::GetName() const
  {
    return "ELayer";
  }

  void ELayerTypeInfo::Init()
  {
    size_ = sizeof(ELayer);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void ELayerTypeInfo::AddEnums()
  {
    mPrefix = "LAYER_";
    AddEnum(StripPrefix("LAYER_None"), LAYER_None);
    AddEnum(StripPrefix("LAYER_Land"), LAYER_Land);
    AddEnum(StripPrefix("LAYER_Seabed"), LAYER_Seabed);
    AddEnum(StripPrefix("LAYER_Sub"), LAYER_Sub);
    AddEnum(StripPrefix("LAYER_Water"), LAYER_Water);
    AddEnum(StripPrefix("LAYER_Air"), LAYER_Air);
    AddEnum(StripPrefix("LAYER_Orbit"), LAYER_Orbit);
    AddEnum(StripPrefix("LAYER_All"), 127);
  }

  scfa::REnumType* preregister_ELayerTypeInfo()
  {
    auto* const typeInfo = AcquireELayerTypeInfo();
    if (!gELayerTypeInfoPreregistered) {
      scfa::PreRegisterRType(typeid(ELayer), typeInfo);
      gELayerTypeInfoPreregistered = true;
    }

    return typeInfo;
  }

  void register_ELayerTypeInfo()
  {
    (void)preregister_ELayerTypeInfo();
  }
} // namespace moho

namespace
{
  struct ELayerTypeInfoBootstrap
  {
    ELayerTypeInfoBootstrap()
    {
      (void)moho::register_ELayerTypeInfo();
    }
  };

  [[maybe_unused]] ELayerTypeInfoBootstrap gELayerTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_ELayerTypeInfo_b64bda,
  moho::register_ELayerTypeInfo
)

SCFA_PREREGISTER_INIT(
  preregister_ELayerTypeInfo_b64bda,
  moho::preregister_ELayerTypeInfo
)
