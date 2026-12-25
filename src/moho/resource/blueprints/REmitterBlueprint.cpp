// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "REmitterBlueprint.h"

#include <new>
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
  scfa::RType* REmitterCurveKey::sType = nullptr;
  scfa::RType* REmitterBlueprintCurve::sType = nullptr;
  scfa::RType* REmitterBlueprint::sType = nullptr;

  /**
   * Returns cached reflection descriptor for `REmitterCurveKey`.
   */
  scfa::RType* REmitterCurveKey::GetClass() const
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(REmitterCurveKey));
    }
    return sType;
  }

  /**
   * Packs `{this, GetClass()}` as a reflection reference handle.
   */
  scfa::RRef REmitterCurveKey::GetDerivedObjectRef()
  {
    return scfa::MakeSelfRef(this);
  }

  /**
   * Runtime destructor for curve-key samples.
   */
  REmitterCurveKey::~REmitterCurveKey() = default;

  REmitterBlueprintCurve::REmitterBlueprintCurve() = default;

  /**
   * Returns cached reflection descriptor for `REmitterBlueprintCurve`.
   */
  scfa::RType* REmitterBlueprintCurve::GetClass() const
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(REmitterBlueprintCurve));
    }
    return sType;
  }

  /**
   * Packs `{this, GetClass()}` as a reflection reference handle.
   */
  scfa::RRef REmitterBlueprintCurve::GetDerivedObjectRef()
  {
    return scfa::MakeSelfRef(this);
  }

  /**
   * Nothing of its own: `~vector<REmitterCurveKey>` is the whole teardown,
   * and MSVC emits it. Both thunks funnel here.
   */
  REmitterBlueprintCurve::~REmitterBlueprintCurve() = default;

  /**
   * Default-constructs an emitter blueprint.
   */
  REmitterBlueprint::REmitterBlueprint() = default;

  /**
   * Tears down `RampTextureName`, `TextureName` and the 21 `REmitterBlueprintCurve` subobjects in reverse declaration
   * order.
   */
  REmitterBlueprint::~REmitterBlueprint() = default;

  /**
   * Returns cached reflection descriptor for `REmitterBlueprint`.
   */
  scfa::RType* REmitterBlueprint::GetClass() const
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(REmitterBlueprint));
    }
    return sType;
  }

  /**
   * Packs `{this, GetClass()}` as a reflection reference handle.
   */
  scfa::RRef REmitterBlueprint::GetDerivedObjectRef()
  {
    return scfa::MakeSelfRef(this);
  }

  /**
   * Emitter cast hook for effect-blueprint unions. Returns `this`.
   */
  REmitterBlueprint* REmitterBlueprint::IsEmitter()
  {
    return this;
  }
} // namespace moho

namespace moho
{
  void REmitterBlueprint::MemberConstruct(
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
    result.SetOwned(scfa::MakeRRef(rules->GetEmitterBlueprint(resId)), 1u);
  }

  void REmitterBlueprint::MemberSaveConstructArgs(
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

  struct REmitterBlueprintSaveConstruct : scfa::SerSaveConstructHelper<REmitterBlueprint>
  {};

  struct REmitterBlueprintConstruct : scfa::SerConstructHelper<REmitterBlueprint>
  {};
} // namespace moho

namespace
{
  moho::REmitterBlueprintSaveConstruct gREmitterBlueprintSaveConstruct;

  moho::REmitterBlueprintConstruct gREmitterBlueprintConstruct;
} // namespace
