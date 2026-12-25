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
  class CRandomStream;

  /**
   * Reflection type init for `RProjectileBlueprintDisplay` (`sizeof = 0x38`).
   */
  struct RProjectileBlueprintDisplay
  {
    RResId MeshBlueprint;
    float UniformScale{0.0f};
    float MeshScaleRange{0.0f};
    float MeshScaleVelocity{0.0f};
    float MeshScaleVelocityRange{0.0f};
    std::uint8_t CameraFollowsProjectile{0};
    float CameraFollowTimeout{1.0f};
    float StrategicIconSize{1.0f};
  };

  /**
   * Reflection type init for `RProjectileBlueprintEconomy` (`sizeof = 0x0C`).
   */
  struct RProjectileBlueprintEconomy
  {
    float BuildTime{10.0f};
    float BuildCostEnergy{0.0f};
    float BuildCostMass{0.0f};
  };

  /**
   * Reflection type init for `RProjectileBlueprintPhysics` (`sizeof = 0x8C`).
   */
  struct RProjectileBlueprintPhysics
  {
    std::uint8_t CollideSurface;
    std::uint8_t CollideEntity;
    std::uint8_t TrackTarget;
    std::uint8_t VelocityAlign;
    std::uint8_t StayUpright;
    std::uint8_t LeadTarget;
    std::uint8_t StayUnderwater;
    std::uint8_t UseGravity;
    float DetonateAboveHeight;
    float DetonateBelowHeight;
    float TurnRate;
    float TurnRateRange;
    float Lifetime;
    float LifetimeRange;
    float InitialSpeed;
    float InitialSpeedRange;
    float MaxSpeed;
    float MaxSpeedRange;
    float Acceleration;
    float AccelerationRange;
    float PositionX;
    float PositionY;
    float PositionZ;
    float PositionXRange;
    float PositionYRange;
    float PositionZRange;
    float DirectionX;
    float DirectionY;
    float DirectionZ;
    float DirectionXRange;
    float DirectionYRange;
    float DirectionZRange;
    float RotationalVelocity;
    float RotationalVelocityRange;
    float MaxZigZag;
    float ZigZagFrequency;
    std::uint8_t DestroyOnWater;
    std::int32_t MinBounceCount;
    std::int32_t MaxBounceCount;
    float BounceVelDamp;
    std::uint8_t RealisticOrdinance;
    std::uint8_t StraightDownOrdinance;

    /**
     * Initializes projectile physics defaults used by blueprint construction.
     */
    RProjectileBlueprintPhysics();
  };

  /**
   * Reflection type init for `RProjectileBlueprint` (`sizeof = 0x268`) and
   * nested fields: `DevStatus`, `Display`,
   * `Economy`, `Physics`.
   */
  struct RProjectileBlueprint : public REntityBlueprint
  {
    /**
     * Reads the owning rules and the blueprint id and hands back the rules' own `RProjectileBlueprint` (owned by the
     * rules, so the archive may not delete it). Inlined into `SerConstructHelper<RProjectileBlueprint>::Construct`.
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

    RProjectileBlueprintPhysics Physics;
    fa::string DevStatus;
    RProjectileBlueprintDisplay Display;
    RProjectileBlueprintEconomy Economy;
    static scfa::RType* sType;

    /**
     * Runs base entity-blueprint construction and seeds projectile-specific
     * display/economy/physics defaults.
     */
    RProjectileBlueprint(RRuleGameRules* owner, const RResId& resId);

    /**
     * Runs non-deleting teardown for projectile-specific string lanes, then
     * delegates to `REntityBlueprint` destruction.
     */
    ~RProjectileBlueprint();

    /**
     * Returns cached reflection descriptor for `RProjectileBlueprint`.
     */
    [[nodiscard]] scfa::RType* GetClass() const;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef();

    /**
     * Runs base entity-blueprint init and canonicalizes `Display.MeshBlueprint`
     * to a completed, lowercase, slash-normalized resource path.
     */
    void OnInitBlueprint();

    /**
     * Samples one random normalized axis and returns launch angular velocity in radians-per-second, using
     * `Physics.RotationalVelocity` and symmetric random spread from `Physics.RotationalVelocityRange`.
     */
    [[nodiscard]] moho::math::Vector3f GetAngularVelocity(CRandomStream* randomStream) const;

    /**
     * Samples a symmetric launch-speed offset around `Physics.InitialSpeed`
     * using `Physics.InitialSpeedRange`.
     */
    [[nodiscard]] float GetRandomInitialSpeed(CRandomStream* randomStream) const;
  };

  /**
   * Samples all three blueprint direction axes, consuming one RNG draw per
   * axis even when its range is zero. Leaves the sampled vector unnormalized.
   */
  [[nodiscard]] moho::math::Vector3f* BuildRandomDirectionVector(
    CRandomStream* randomStream,
    moho::math::Vector3f* destination,
    const RProjectileBlueprint* blueprint
  );
} // namespace moho
