// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "RTrailBlueprintTypeInfo.h"

#include <cstdlib>
#include <cstdint>
#include <new>
#include <typeinfo>

#include "moho/resource/blueprints/REffectBlueprint.h"
#include "moho/resource/blueprints/RTrailBlueprint.h"
#include "moho/resource/RResId.h"

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::RTrailBlueprintTypeInfo;

  [[nodiscard]] TypeInfo& AcquireRTrailBlueprintTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  scfa::RRef MakeTrailBlueprintRef(
    moho::RTrailBlueprint* object
  )
  {
    scfa::RRef out{};
    out.mObj = object;
    out.mType = scfa::RTypeOf<moho::RTrailBlueprint>();
    return out;
  }

  scfa::RRef NewTrailBlueprintRef()
  {
    return MakeTrailBlueprintRef(new moho::RTrailBlueprint());
  }

  scfa::RRef ConstructTrailBlueprintRef(
    void* objectMemory
  )
  {
    if (!objectMemory) {
      return MakeTrailBlueprintRef(nullptr);
    }

    auto* const object = new (objectMemory) moho::RTrailBlueprint();
    return MakeTrailBlueprintRef(object);
  }

  void DeleteTrailBlueprintObject(
    void* objectMemory
  )
  {
    delete static_cast<moho::RTrailBlueprint*>(objectMemory);
  }

  void DestroyTrailBlueprintObject(
    void* objectMemory
  )
  {
    if (!objectMemory) {
      return;
    }

    static_cast<moho::RTrailBlueprint*>(objectMemory)->~RTrailBlueprint();
  }

  /**
   * Binds the callback lanes used by `RTrailBlueprintTypeInfo` for object
   * allocation, placement construction, deletion, and destruction.
   */
  [[nodiscard]] TypeInfo* BindTrailBlueprintTypeInfoHookLanes(
    TypeInfo* const typeInfo
  )
  {
    typeInfo->newRefFunc_ = &NewTrailBlueprintRef;
    typeInfo->ctorRefFunc_ = &ConstructTrailBlueprintRef;
    typeInfo->deleteFunc_ = &DeleteTrailBlueprintObject;
    typeInfo->dtrFunc_ = &DestroyTrailBlueprintObject;
    return typeInfo;
  }

  struct RTrailBlueprintTypeInfoBootstrap
  {
    RTrailBlueprintTypeInfoBootstrap()
    {
      moho::register_RTrailBlueprintTypeInfo();
    }
  };

  RTrailBlueprintTypeInfoBootstrap gRTrailBlueprintTypeInfoBootstrap;
} // namespace

namespace moho
{
  RTrailBlueprintTypeInfo::RTrailBlueprintTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(RTrailBlueprint), this);
  }

  RTrailBlueprintTypeInfo::~RTrailBlueprintTypeInfo() = default;

  const char* RTrailBlueprintTypeInfo::GetName() const
  {
    return "RTrailBlueprint";
  }

  /**
   * Registers `REffectBlueprint` as this type's reflected base at offset 0 - single
   * inheritance, so the sub-object starts where the object does.
   */
  void RTrailBlueprintTypeInfo::AddBase_REffectBlueprint(
    scfa::RType* typeInfo
  )
  {
    scfa::AddReflectedBase<moho::REffectBlueprint>(typeInfo);
  }

  /**
   * Sets `RTrailBlueprint` size, binds lifetime/new/delete hooks, registers
   * `REffectBlueprint` base metadata, and publishes trail-specific fields.
   */
  void RTrailBlueprintTypeInfo::Init()
  {
    size_ = sizeof(RTrailBlueprint);
    (void)BindTrailBlueprintTypeInfoHookLanes(this);
    AddBase_REffectBlueprint(this);
    scfa::RType::Init();
    AddFields(this);
    Finish();
  }

  void RTrailBlueprintTypeInfo::AddFields(
    scfa::RType* const typeInfo
  )
  {
    typeInfo->AddField<moho::RResId>("BlueprintId", offsetof(RTrailBlueprint, BlueprintId), 3, "Blueprint ID");
    typeInfo->AddField<float>("Lifetime", offsetof(RTrailBlueprint, Lifetime), 3, "Lifetime of emitter");
    typeInfo->AddField<float>("TrailLength", offsetof(RTrailBlueprint, TrailLength), 3, "Trail Length");
    typeInfo->AddField<float>("Size", offsetof(RTrailBlueprint, StartSize), 3, "Startsize");
    typeInfo->AddField<float>("SortOrder", offsetof(RTrailBlueprint, SortOrder), 3, "Sort Order");
    typeInfo->AddField<std::int32_t>("BlendMode", offsetof(RTrailBlueprint, BlendMode), 3, "BlendMode");
    typeInfo->AddField<float>(
      "TextureRepeatRate", offsetof(RTrailBlueprint, TextureRepeatRate), 3, "Texture repeat rate in units"
    );
    typeInfo->AddField<float>("LODCutoff", offsetof(RTrailBlueprint, LODCutoff), 3, "cutoff distance");
    typeInfo->AddField<bool>(
      "EmitIfVisible", offsetof(RTrailBlueprint, EmitIfVisible), 3, "Emit particles ONLY if this is emitter is visible"
    );
    typeInfo->AddField<bool>(
      "CatchupEmit",
      offsetof(RTrailBlueprint, CatchupEmit),
      3,
      "catchup particles for the ticks that we weren't visible"
    );
    typeInfo->AddField<fa::string>(
      "RepeatTexture", offsetof(RTrailBlueprint, RepeatTexture), 3, "name of texture that repeats"
    );
    typeInfo->AddField<fa::string>("RampTexture", offsetof(RTrailBlueprint, RampTexture), 3, "RampTextureName");
  }

  void register_RTrailBlueprintTypeInfo()
  {
    (void)AcquireRTrailBlueprintTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_RTrailBlueprintTypeInfo_19d3be,
  moho::register_RTrailBlueprintTypeInfo
)
