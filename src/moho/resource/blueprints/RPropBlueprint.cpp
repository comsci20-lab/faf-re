// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "RPropBlueprint.h"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <limits>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "moho/resource/RResId.h"
#include "moho/sim/RRuleGameRules.h"
#include "scfa/core/containers/ArchiveSerialization.h"

namespace
{

} // namespace

namespace moho
{
  scfa::RType* RPropBlueprint::sType = nullptr;

  /**
   * Runs base entity-blueprint construction with `(owner, resId)` and
   * restores prop blueprint display/defense/economy defaults.
   */
  RPropBlueprint::RPropBlueprint(
    RRuleGameRules* const owner,
    const RResId& resId
  )
    : REntityBlueprint(owner, resId)
    , Display()
    , Defense()
    , Economy()
  {
    Display.MeshBlueprint.name.tidy(false, 0U);
    Display.UniformScale = 1.0f;
    Defense.MaxHealth = 1.0f;
    Defense.Health = 1.0f;
    Economy.ReclaimMassMax = 0.0f;
    Economy.ReclaimEnergyMax = 0.0f;
  }

  /**
   * Local source-compat convenience constructor for scratch/default lanes.
   */
  RPropBlueprint::RPropBlueprint()
    : RPropBlueprint(nullptr, RResId{})
  {}

  /**
   * Releases `Display.MeshBlueprint.name` storage -- the only lane `RPropBlueprint` owns beyond its `REntityBlueprint`
   * base -- then chains into base destruction.
   */
  RPropBlueprint::~RPropBlueprint()
  {
    Display.MeshBlueprint.name.tidy(true, 0U);
  }

  /**
   * Returns cached reflection descriptor for `RPropBlueprint`.
   */
  scfa::RType* RPropBlueprint::GetClass() const
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(RPropBlueprint));
    }
    return sType;
  }

  /**
   * Packs `{this, GetClass()}` as a reflection reference handle.
   */
  scfa::RRef RPropBlueprint::GetDerivedObjectRef()
  {
    return scfa::MakeSelfRef(this);
  }

  /**
   * Runs base entity-blueprint init and canonicalizes `Display.MeshBlueprint`
   * to a completed, lowercase, slash-normalized resource path.
   */
  void RPropBlueprint::OnInitBlueprint()
  {
    REntityBlueprint::OnInitBlueprint();

    fa::string completedMeshPath = RES_CompletePath(Display.MeshBlueprint.name.c_str(), mSource.c_str());
    scfa::STR_NormalizeFilenameLowerSlash(completedMeshPath);
    Display.MeshBlueprint.name.assign_owned(completedMeshPath.view());
  }
} // namespace moho

namespace moho
{
  void RPropBlueprint::MemberConstruct(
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
    result.SetOwned(scfa::MakeRRef(rules->GetPropBlueprint(resId)), 1u);
  }

  void RPropBlueprint::MemberSaveConstructArgs(
    scfa::WriteArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerSaveConstructArgsResult& result
  )
  {
    archive.WritePointer(mOwner, scfa::TrackedPointerState::Unowned, scfa::RRef{});
    archive.WriteString(&mBlueprintId);
    result.SetOwned(1u);
  }

  struct RPropBlueprintSaveConstruct : scfa::SerSaveConstructHelper<RPropBlueprint>
  {};

  struct RPropBlueprintConstruct : scfa::SerConstructHelper<RPropBlueprint>
  {};
} // namespace moho

namespace
{
  moho::RPropBlueprintSaveConstruct gRPropBlueprintSaveConstruct;

  moho::RPropBlueprintConstruct gRPropBlueprintConstruct;
} // namespace
