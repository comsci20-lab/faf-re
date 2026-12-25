// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "legacy/containers/String.h"
#include "moho/math/Vector4f.h"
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
   * Reflection type init for `RBeamBlueprint` (`sizeof = 0x84`) and fields:
   * `Length`, `Lifetime`, `Thickness`,
   * `UShift`, `VShift`, `TextureName`,
   * `StartColor`, `EndColor`, `LODCutoff`,
   * `RepeatRate`, `BlendMode`.
   */
  struct RBeamBlueprint : public REffectBlueprint
  {
    /**
     * Reads the owning rules and the blueprint id and hands back the rules' own `RBeamBlueprint` (owned by the rules,
     * so the archive may not delete it). Inlined into `SerConstructHelper<RBeamBlueprint>::Construct`.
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

    /**
     * Initializes base effect-blueprint ownership lanes and beam defaults:
     * length/lifetime/thickness, texture/color ramps, LOD cutoff, and blend mode.
     */
    RBeamBlueprint();

    /**
     * Releases beam texture string storage and resets base resource-id storage.
     */
    ~RBeamBlueprint() override;

    float Length{10.0f};
    float Lifetime{1.0f};
    float Thickness{1.0f};
    float UShift{0.0f};
    float VShift{0.0f};
    fa::string TextureName;
    Vector4f StartColor{1.0f, 1.0f, 1.0f, 0.0f};
    Vector4f EndColor{1.0f, 1.0f, 1.0f, 0.0f};
    float LODCutoff{200.0f};
    float RepeatRate{0.0f};
    std::int32_t BlendMode{3};
    static scfa::RType* sType;

    /**
     * Returns cached reflection descriptor for `RBeamBlueprint`.
     */
    [[nodiscard]] scfa::RType* GetClass() const override;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef() override;

    /**
     * Beam cast hook for effect-blueprint unions. Returns `this`.
     */
    [[nodiscard]] RBeamBlueprint* IsBeam() override;
  };
} // namespace moho
