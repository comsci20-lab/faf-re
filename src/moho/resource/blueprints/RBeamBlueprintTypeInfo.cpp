// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/resource/blueprints/RBeamBlueprintTypeInfo.h"

#include <cstdlib>
#include <cstdint>
#include <new>
#include <typeinfo>

#include "moho/resource/blueprints/RBeamBlueprint.h"
#include "moho/resource/blueprints/REffectBlueprint.h"

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::RBeamBlueprintTypeInfo;

  [[nodiscard]] TypeInfo& AcquireRBeamBlueprintTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] scfa::RRef MakeBeamBlueprintRef(
    moho::RBeamBlueprint* object
  )
  {
    scfa::RRef out{};
    out.mObj = object;
    out.mType = scfa::RTypeOf<moho::RBeamBlueprint>();
    return out;
  }

  [[nodiscard]] scfa::RRef NewBeamBlueprintRef()
  {
    return MakeBeamBlueprintRef(new moho::RBeamBlueprint());
  }

  [[nodiscard]] scfa::RRef ConstructBeamBlueprintRef(
    void* objectMemory
  )
  {
    if (!objectMemory) {
      return MakeBeamBlueprintRef(nullptr);
    }

    auto* const object = new (objectMemory) moho::RBeamBlueprint();
    return MakeBeamBlueprintRef(object);
  }

  void DeleteBeamBlueprintObject(
    void* objectMemory
  )
  {
    delete static_cast<moho::RBeamBlueprint*>(objectMemory);
  }

  void DestroyBeamBlueprintObject(
    void* objectMemory
  )
  {
    if (!objectMemory) {
      return;
    }

    static_cast<moho::RBeamBlueprint*>(objectMemory)->~RBeamBlueprint();
  }

  /**
   * Binds the callback lanes used by `RBeamBlueprintTypeInfo` for object
   * allocation, placement construction, deletion, and destruction.
   */
  [[nodiscard]] TypeInfo* BindBeamBlueprintTypeInfoHookLanes(
    TypeInfo* const typeInfo
  )
  {
    typeInfo->newRefFunc_ = &NewBeamBlueprintRef;
    typeInfo->ctorRefFunc_ = &ConstructBeamBlueprintRef;
    typeInfo->deleteFunc_ = &DeleteBeamBlueprintObject;
    typeInfo->dtrFunc_ = &DestroyBeamBlueprintObject;
    return typeInfo;
  }

  struct RBeamBlueprintTypeInfoBootstrap
  {
    RBeamBlueprintTypeInfoBootstrap()
    {
      moho::register_RBeamBlueprintTypeInfo();
    }
  };

  RBeamBlueprintTypeInfoBootstrap gRBeamBlueprintTypeInfoBootstrap;
} // namespace

namespace moho
{
  RBeamBlueprintTypeInfo::RBeamBlueprintTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(RBeamBlueprint), this);
  }

  RBeamBlueprintTypeInfo::~RBeamBlueprintTypeInfo() = default;

  const char* RBeamBlueprintTypeInfo::GetName() const
  {
    return "RBeamBlueprint";
  }

  /**
   * Registers `REffectBlueprint` as this type's reflected base at offset 0 - single
   * inheritance, so the sub-object starts where the object does.
   */
  void RBeamBlueprintTypeInfo::AddBase_REffectBlueprint(
    scfa::RType* const typeInfo
  )
  {
    scfa::AddReflectedBase<moho::REffectBlueprint>(typeInfo);
  }

  void RBeamBlueprintTypeInfo::Init()
  {
    size_ = sizeof(RBeamBlueprint);
    (void)BindBeamBlueprintTypeInfoHookLanes(this);
    AddBase_REffectBlueprint(this);
    scfa::RType::Init();
    AddFields(this);
    Finish();
  }

  void RBeamBlueprintTypeInfo::AddFields(
    scfa::RType* const typeInfo
  )
  {
    typeInfo->AddField<float>("Length", offsetof(RBeamBlueprint, Length), 3, "Total length of beam");
    typeInfo->AddField<float>("Lifetime", offsetof(RBeamBlueprint, Lifetime), 3, "Lifetime of the emitter");
    typeInfo->AddField<float>("Thickness", offsetof(RBeamBlueprint, Thickness), 3, "Thickness of the beam");
    typeInfo->AddField<float>("LODCutoff", offsetof(RBeamBlueprint, LODCutoff), 3, "cutoff distance");
    typeInfo->AddField<fa::string>("TextureName", offsetof(RBeamBlueprint, TextureName), 3, "Filename of texture");
    scfa::RField* const startColorField =
      typeInfo->AddField<moho::Vector4f>("StartColor", offsetof(RBeamBlueprint, StartColor));
    startColorField->mFlags = 3;
    startColorField->mDesc = "RGBA start color of beam";
    scfa::RField* const endColorField =
      typeInfo->AddField<moho::Vector4f>("EndColor", offsetof(RBeamBlueprint, EndColor));
    endColorField->mFlags = 3;
    endColorField->mDesc = "RGBA end color of beam";
    typeInfo->AddField<float>("UShift", offsetof(RBeamBlueprint, UShift), 3, "U Texture shift of beam texture");
    typeInfo->AddField<float>("VShift", offsetof(RBeamBlueprint, VShift), 3, "V Texture shift of beam texture");
    typeInfo->AddField<float>(
      "RepeatRate", offsetof(RBeamBlueprint, RepeatRate), 3, "How often the texture repeats per ogrid"
    );
    typeInfo->AddField<std::int32_t>("Blendmode", offsetof(RBeamBlueprint, BlendMode), 3, "blendmode of this beam");
  }

  void register_RBeamBlueprintTypeInfo()
  {
    (void)AcquireRBeamBlueprintTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_RBeamBlueprintTypeInfo_860a8a,
  moho::register_RBeamBlueprintTypeInfo
)
