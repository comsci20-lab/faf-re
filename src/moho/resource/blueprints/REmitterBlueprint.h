// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "legacy/containers/Vector.h"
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
   * Reflection type init for emitter-curve key samples (`sizeof = 0x10`).
   */
  class REmitterCurveKey : public scfa::RObject
  {
  public:
    float X{0.0f};
    float Y{0.0f};
    float Z{0.0f};
    static scfa::RType* sType;

    /**
     * Returns cached reflection descriptor for `REmitterCurveKey`.
     */
    [[nodiscard]] scfa::RType* GetClass() const override;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef() override;

    /**
     * Runtime destructor for curve-key samples.
     */
    ~REmitterCurveKey() override;
  };

  /**
   * `REmitterBlueprintCurve::Keys`, registered with `std::vector` RTTI. Its
   * `_Tidy` destroys each element through its virtual destructor, frees the
   * block and nulls the three pointers.
   */
  using REmitterCurveKeyListStorage = fa::vector<REmitterCurveKey>;

  /**
   * Reflection type init for `REmitterBlueprintCurve` (`sizeof = 0x18`) and fields:
   * `XRange`, `Keys`.
   */
  class REmitterBlueprintCurve : public scfa::RObject
  {
  public:
    float XRange{0.0f};
    REmitterCurveKeyListStorage Keys;
    static scfa::RType* sType;

    REmitterBlueprintCurve();

    /**
     * Returns cached reflection descriptor for `REmitterBlueprintCurve`.
     */
    [[nodiscard]] scfa::RType* GetClass() const override;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef() override;

    /**
     * Releases key-storage payload for this curve instance.
     */
    ~REmitterBlueprintCurve() override;
  };

  /**
   * Reflection type init for `REmitterBlueprint` with 21 curve blocks, emitter
   * flags, timing/render scalars, and texture strings (`TextureName`,
   * `RampTextureName`).
   */
  struct REmitterBlueprint : public REffectBlueprint
  {
    /**
     * Reads the owning rules and the blueprint id and hands back the rules' own `REmitterBlueprint` (owned by the
     * rules, so the archive may not delete it). Inlined into `SerConstructHelper<REmitterBlueprint>::Construct`.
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

    REmitterBlueprintCurve SizeCurve;
    REmitterBlueprintCurve XDirectionCurve;
    REmitterBlueprintCurve YDirectionCurve;
    REmitterBlueprintCurve ZDirectionCurve;
    REmitterBlueprintCurve EmitRateCurve;
    REmitterBlueprintCurve LifetimeCurve;
    REmitterBlueprintCurve VelocityCurve;
    REmitterBlueprintCurve XAccelCurve;
    REmitterBlueprintCurve YAccelCurve;
    REmitterBlueprintCurve ZAccelCurve;
    REmitterBlueprintCurve ResistanceCurve;
    REmitterBlueprintCurve StartSizeCurve;
    REmitterBlueprintCurve EndSizeCurve;
    REmitterBlueprintCurve InitialRotationCurve;
    REmitterBlueprintCurve RotationRateCurve;
    REmitterBlueprintCurve FrameRateCurve;
    REmitterBlueprintCurve TextureSelectionCurve;
    REmitterBlueprintCurve XPosCurve;
    REmitterBlueprintCurve YPosCurve;
    REmitterBlueprintCurve ZPosCurve;
    REmitterBlueprintCurve RampSelectionCurve;
    std::uint8_t LocalVelocity{1};
    std::uint8_t LocalAcceleration{0};
    std::uint8_t Gravity{0};
    std::uint8_t AlignRotation{0};
    std::uint8_t AlignToBone{0};
    std::uint8_t EmitIfVisible{1};
    std::uint8_t CatchupEmit{1};
    std::uint8_t CreateIfVisible{0};
    std::uint8_t ParticleResistance{0};
    std::uint8_t Flat{0};
    std::uint8_t InterpolateEmission{1};
    std::uint8_t SnapToWaterline{1};
    std::uint8_t OnlyEmitOnWater{0};
    float TextureStripCount{1.0f};
    float SortOrder{0.0f};
    float LODCutoff{100.0f};
    float Lifetime{0.0f};
    float RepeatTime{0.0f};
    float TextureFrameCount{0.0f};
    std::int32_t BlendMode{0};
    fa::string TextureName;
    fa::string RampTextureName;
    static scfa::RType* sType;

    /**
     * Default-constructs an emitter blueprint: zero-initializes the 21 curve subobjects, resets emitter flag bytes to
     * their defaults, sets the texture-strip count to 1.0, the LOD cutoff to 100.0.
     */
    REmitterBlueprint();

    /**
     * Returns cached reflection descriptor for `REmitterBlueprint`.
     */
    [[nodiscard]] scfa::RType* GetClass() const override;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef() override;

    /**
     * Emitter cast hook for effect-blueprint unions. Returns `this`.
     */
    [[nodiscard]] REmitterBlueprint* IsEmitter() override;

    /**
     * Emitter blueprint destructor body. Releases the two emitter texture-name strings (`RampTextureName`
     * then `TextureName`).
     */
    ~REmitterBlueprint() override;
  };
} // namespace moho
