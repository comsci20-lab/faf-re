// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "RBeamBlueprint.h"

#include <typeinfo>

#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/containers/WriteArchive.h"
#include "moho/resource/RResId.h"
#include "moho/sim/RRuleGameRules.h"

namespace moho
{
  scfa::RType* RBeamBlueprint::sType = nullptr;

  /**
   * Initializes base effect-blueprint ownership lanes and beam defaults:
   * length/lifetime/thickness, texture/color ramps, LOD cutoff, and blend mode.
   */
  RBeamBlueprint::RBeamBlueprint()
  {
    mOwnerRules = nullptr;
    BlueprintId = RResId{};

    Length = 10.0f;
    Lifetime = 1.0f;
    Thickness = 1.0f;
    UShift = 0.0f;
    VShift = 0.0f;

    HighFidelity = 1u;
    MedFidelity = 1u;
    LowFidelity = 1u;

    TextureName = fa::string{};
    StartColor = Vector4f(1.0f, 1.0f, 1.0f, 0.0f);
    EndColor = Vector4f(1.0f, 1.0f, 1.0f, 0.0f);

    LODCutoff = 200.0f;
    RepeatRate = 0.0f;
    BlendMode = 3;
  }

  /**
   * Releases beam texture string storage and resets base resource-id storage.
   */
  RBeamBlueprint::~RBeamBlueprint()
  {
    TextureName.tidy(true, 0U);
    BlueprintId.name.tidy(true, 0U);
  }

  /**
   * Returns cached reflection descriptor for `RBeamBlueprint`.
   */
  scfa::RType* RBeamBlueprint::GetClass() const
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(RBeamBlueprint));
    }
    return sType;
  }

  /**
   * Packs `{this, GetClass()}` as a reflection reference handle.
   */
  scfa::RRef RBeamBlueprint::GetDerivedObjectRef()
  {
    return scfa::MakeSelfRef(this);
  }

  /**
   * Beam cast hook for effect-blueprint unions. Returns `this`.
   */
  RBeamBlueprint* RBeamBlueprint::IsBeam()
  {
    return this;
  }
} // namespace moho

namespace moho
{
  void RBeamBlueprint::MemberConstruct(
    scfa::ReadArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerConstructResult& result
  )
  {
    RRuleGameRules* rules = nullptr;
    const scfa::RRef owner{};
    archive.ReadPointer(&rules, &owner);
    fa::string id;
    archive.ReadString(&id);
    RResId resId{};
    scfa::STR_CopyFilename(&resId.name, &id);
    result.SetOwned(scfa::MakeRRef(rules->GetBeamBlueprint(resId)), 1u);
  }

  void RBeamBlueprint::MemberSaveConstructArgs(
    scfa::WriteArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerSaveConstructArgsResult& result
  )
  {
    archive.WritePointer(mOwnerRules, scfa::TrackedPointerState::Unowned, scfa::RRef{});
    archive.WriteString(&BlueprintId.name);
    result.SetOwned(1u);
  }

  struct RBeamBlueprintSaveConstruct : scfa::SerSaveConstructHelper<RBeamBlueprint>
  {};

  struct RBeamBlueprintConstruct : scfa::SerConstructHelper<RBeamBlueprint>
  {};
} // namespace moho

namespace
{
  moho::RBeamBlueprintSaveConstruct gRBeamBlueprintSaveConstruct;

  moho::RBeamBlueprintConstruct gRBeamBlueprintConstruct;
} // namespace
