// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "legacy/containers/String.h"
#include "moho/resource/blueprints/REffectBlueprint.h"

namespace scfa
{
  class RRef;
  class RType;
} // namespace scfa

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
   * Reflection type init for `RTrailBlueprint` (`sizeof = 0x80`) and fields:
   * `Lifetime`, `TrailLength`, `StartSize`,
   * `SortOrder`, `BlendMode`, `LODCutoff`,
   * `EmitIfVisible`, `CatchupEmit`,
   * `TextureRepeatRate`, `RepeatTexture`,
   * `RampTexture`.
   */
  struct RTrailBlueprint : public REffectBlueprint
  {
    /**
     * Reads the owning rules and the blueprint id and hands back the rules' own `RTrailBlueprint` (owned by the rules,
     * so the archive may not delete it). Inlined into `SerConstructHelper<RTrailBlueprint>::Construct`.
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

    float Lifetime;
    float TrailLength;
    float StartSize;
    float SortOrder;
    std::int32_t BlendMode;
    float LODCutoff;
    std::uint8_t EmitIfVisible;
    std::uint8_t CatchupEmit;
    float TextureRepeatRate;
    fa::string RepeatTexture;
    fa::string RampTexture;
    static scfa::RType* sType;

    /**
     * Initializes trail-blueprint defaults and empty texture string storage.
     */
    RTrailBlueprint();

    /**
     * Releases trail texture string storage and resets base resource-id storage.
     */
    ~RTrailBlueprint() override;

    /**
     * Returns cached reflection descriptor for `RTrailBlueprint`.
     */
    [[nodiscard]] scfa::RType* GetClass() const override;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef() override;

    /**
     * Trail cast hook for effect-blueprint unions. Returns `this`.
     */
    [[nodiscard]] RTrailBlueprint* IsTrail() override;
  };
} // namespace moho
