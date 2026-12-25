// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "RTrailBlueprint.h"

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
  scfa::RType* RTrailBlueprint::sType = nullptr;

  /**
   * Initializes trail-blueprint defaults and empty texture string storage.
   */
  RTrailBlueprint::RTrailBlueprint()
    : Lifetime(0.0f)
    , TrailLength(0.0f)
    , StartSize(0.0f)
    , SortOrder(0.0f)
    , BlendMode(0)
    , LODCutoff(100.0f)
    , EmitIfVisible(1)
    , CatchupEmit(1)
    , TextureRepeatRate(0.0f)
    , RepeatTexture()
    , RampTexture()
  {}

  /**
   * Releases trail texture string storage and resets base resource-id storage.
   */
  RTrailBlueprint::~RTrailBlueprint()
  {
    RampTexture.tidy(true, 0U);
    RepeatTexture.tidy(true, 0U);
    BlueprintId.name.tidy(true, 0U);
  }

  /**
   * Returns cached reflection descriptor for `RTrailBlueprint`.
   */
  scfa::RType* RTrailBlueprint::GetClass() const
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(RTrailBlueprint));
    }
    return sType;
  }

  /**
   * Packs `{this, GetClass()}` as a reflection reference handle.
   */
  scfa::RRef RTrailBlueprint::GetDerivedObjectRef()
  {
    return scfa::MakeSelfRef(this);
  }

  /**
   * Trail cast hook for effect-blueprint unions. Returns `this`.
   */
  RTrailBlueprint* RTrailBlueprint::IsTrail()
  {
    return this;
  }
} // namespace moho

namespace moho
{
  void RTrailBlueprint::MemberConstruct(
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
    result.SetOwned(scfa::MakeRRef(rules->GetTrailBlueprint(resId)), 1u);
  }

  void RTrailBlueprint::MemberSaveConstructArgs(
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

  struct RTrailBlueprintSaveConstruct : scfa::SerSaveConstructHelper<RTrailBlueprint>
  {};

  struct RTrailBlueprintConstruct : scfa::SerConstructHelper<RTrailBlueprint>
  {};
} // namespace moho

namespace
{
  moho::RTrailBlueprintSaveConstruct gRTrailBlueprintSaveConstruct;

  moho::RTrailBlueprintConstruct gRTrailBlueprintConstruct;
} // namespace
