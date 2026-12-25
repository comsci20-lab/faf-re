// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "moho/entity/REntityBlueprint.h"
#include "moho/resource/RResId.h"

namespace scfa
{
  class ReadArchive;
  class RRef;
  class SerConstructResult;
  class SerSaveConstructArgsResult;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  /**
   * Reflection type init for `RPropBlueprintDisplay`
   * (`MeshBlueprint`, `UniformScale`, size 0x20).
   */
  struct RPropBlueprintDisplay
  {
    RResId MeshBlueprint;
    float UniformScale;
  };

  /**
   * Reflection type init for `RPropBlueprintDefense` (`MaxHealth`, `Health`).
   */
  struct RPropBlueprintDefense
  {
    float MaxHealth;
    float Health;
  };

  /**
   * Reflection type init for `RPropBlueprintEconomy` (`ReclaimMassMax`, `ReclaimEnergyMax`).
   */
  struct RPropBlueprintEconomy
  {
    float ReclaimMassMax;
    float ReclaimEnergyMax;
  };

  /**
   * Reflection type init sets `sizeof(RPropBlueprint) = 0x1AC` and
   * registers nested fields: `Display`, `Defense`,
   * `Economy`.
   */
  struct RPropBlueprint : public REntityBlueprint
  {
    /**
     * Reads the owning rules and the blueprint id and hands back the rules' own `RPropBlueprint` (owned by the rules,
     * so the archive may not delete it). Inlined into `SerConstructHelper<RPropBlueprint>::Construct`.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Saves the owning rules (unowned) and the blueprint id for
     * `MemberConstruct` to look the blueprint up by.
     */
    void MemberSaveConstructArgs(
      scfa::WriteArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerSaveConstructArgsResult& result
    );

    RPropBlueprintDefense Defense;
    RPropBlueprintEconomy Economy;
    RPropBlueprintDisplay Display;
    static scfa::RType* sType;

    /**
     * Runs base entity-blueprint construction with `(owner, resId)` and seeds
     * prop display/defense/economy defaults.
     */
    RPropBlueprint(RRuleGameRules* owner, const RResId& resId);

    /**
     * Local source-compat convenience constructor for scratch/default lanes.
     */
    RPropBlueprint();

    /**
     * Releases `Display.MeshBlueprint.name` storage (the only lane `RPropBlueprint` owns beyond its base), then chains
     * into `REntityBlueprint` destruction.
     */
    ~RPropBlueprint() override;

    /**
     * Returns cached reflection descriptor for `RPropBlueprint`.
     */
    [[nodiscard]] scfa::RType* GetClass() const override;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef() override;

    /**
     * Runs base entity-blueprint init and canonicalizes `Display.MeshBlueprint`
     * to a completed, lowercase, slash-normalized resource path.
     */
    void OnInitBlueprint() override;
  };
} // namespace moho
