// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "RProjectileBlueprintNestedTypeInfo.h"

#include <typeinfo>

#include "moho/resource/RResId.h"
#include "moho/resource/blueprints/RProjectileBlueprint.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using DisplayTypeInfo = moho::RProjectileBlueprintDisplayTypeInfo;
  using EconomyTypeInfo = moho::RProjectileBlueprintEconomyTypeInfo;
  using PhysicsTypeInfo = moho::RProjectileBlueprintPhysicsTypeInfo;

  [[nodiscard]] DisplayTypeInfo& AcquireRProjectileBlueprintDisplayTypeInfo()
  {
    static DisplayTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] EconomyTypeInfo& AcquireRProjectileBlueprintEconomyTypeInfo()
  {
    static EconomyTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] PhysicsTypeInfo& AcquireRProjectileBlueprintPhysicsTypeInfo()
  {
    static PhysicsTypeInfo sInstance;
    return sInstance;
  }

  struct RProjectileBlueprintNestedTypeInfoBootstrap
  {
    RProjectileBlueprintNestedTypeInfoBootstrap()
    {
      moho::register_RProjectileBlueprintDisplayTypeInfo();
      moho::register_RProjectileBlueprintEconomyTypeInfo();
      moho::register_RProjectileBlueprintPhysicsTypeInfo();
    }
  };

  RProjectileBlueprintNestedTypeInfoBootstrap gRProjectileBlueprintNestedTypeInfoBootstrap;
} // namespace

namespace moho
{
  RProjectileBlueprintDisplayTypeInfo::RProjectileBlueprintDisplayTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(RProjectileBlueprintDisplay), this);
  }

  RProjectileBlueprintDisplayTypeInfo::~RProjectileBlueprintDisplayTypeInfo() = default;

  const char* RProjectileBlueprintDisplayTypeInfo::GetName() const
  {
    return "RProjectileBlueprintDisplay";
  }

  /**
   * Registers projectile display field descriptors and descriptions.
   */
  void RProjectileBlueprintDisplayTypeInfo::AddFields(
    scfa::RType* const typeInfo
  )
  {
    typeInfo->AddField<moho::RResId>(
      "MeshBlueprint",
      offsetof(RProjectileBlueprintDisplay, MeshBlueprint),
      3,
      "Mesh to use as the display of this projectile"
    );
    typeInfo->AddField<float>(
      "UniformScale", offsetof(RProjectileBlueprintDisplay, UniformScale), 3, "Uniform scale to apply to mesh"
    );
    typeInfo->AddField<float>(
      "MeshScaleRange",
      offsetof(RProjectileBlueprintDisplay, MeshScaleRange),
      3,
      "range uniform scale of this projectile"
    );
    typeInfo->AddField<float>(
      "MeshScaleVelocity", offsetof(RProjectileBlueprintDisplay, MeshScaleVelocity), 3, "rate at which scale changes"
    );
    typeInfo->AddField<float>(
      "MeshScaleVelocityRange",
      offsetof(RProjectileBlueprintDisplay, MeshScaleVelocityRange),
      3,
      "range rate at which scale changes"
    );
    typeInfo->AddField<bool>(
      "CameraFollowsProjectile",
      offsetof(RProjectileBlueprintDisplay, CameraFollowsProjectile),
      3,
      "Set if tracking camera should follow this projectile when it's created."
    );
    typeInfo->AddField<float>(
      "CameraFollowTimeout",
      offsetof(RProjectileBlueprintDisplay, CameraFollowTimeout),
      3,
      "After I die, how long until we snap the camera back to the launcher?"
    );
    typeInfo->AddField<float>(
      "StrategicIconSize",
      offsetof(RProjectileBlueprintDisplay, StrategicIconSize),
      3,
      "How large is the strategic icon square for the projectile"
    );
  }

  /**
   * Sets `RProjectileBlueprintDisplay` size and publishes display field
   * metadata.
   */
  void RProjectileBlueprintDisplayTypeInfo::Init()
  {
    size_ = sizeof(RProjectileBlueprintDisplay);
    scfa::RType::Init();
    AddFields(this);
    Finish();
  }

  RProjectileBlueprintEconomyTypeInfo::RProjectileBlueprintEconomyTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(RProjectileBlueprintEconomy), this);
  }

  RProjectileBlueprintEconomyTypeInfo::~RProjectileBlueprintEconomyTypeInfo() = default;

  const char* RProjectileBlueprintEconomyTypeInfo::GetName() const
  {
    return "RProjectileBlueprintEconomy";
  }

  /**
   * Registers projectile economy field descriptors and descriptions.
   */
  void RProjectileBlueprintEconomyTypeInfo::AddFields(
    scfa::RType* const typeInfo
  )
  {
    typeInfo->AddField<float>(
      "BuildCostEnergy",
      offsetof(RProjectileBlueprintEconomy, BuildCostEnergy),
      3,
      "Energy cost to build this projectile"
    );
    typeInfo->AddField<float>(
      "BuildCostMass", offsetof(RProjectileBlueprintEconomy, BuildCostMass), 3, "Mass cost to build this projectile"
    );
    typeInfo->AddField<float>(
      "BuildTime", offsetof(RProjectileBlueprintEconomy, BuildTime), 3, "Time in seconds to build this projectile"
    );
  }

  /**
   * Sets `RProjectileBlueprintEconomy` size and publishes economy field
   * metadata.
   */
  void RProjectileBlueprintEconomyTypeInfo::Init()
  {
    size_ = sizeof(RProjectileBlueprintEconomy);
    scfa::RType::Init();
    AddFields(this);
    Finish();
  }

  RProjectileBlueprintPhysicsTypeInfo::RProjectileBlueprintPhysicsTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(RProjectileBlueprintPhysics), this);
  }

  RProjectileBlueprintPhysicsTypeInfo::~RProjectileBlueprintPhysicsTypeInfo() = default;

  const char* RProjectileBlueprintPhysicsTypeInfo::GetName() const
  {
    return "RProjectileBlueprintPhysics";
  }

  /**
   * Registers projectile physics field descriptors and descriptions.
   */
  void RProjectileBlueprintPhysicsTypeInfo::AddFields(
    scfa::RType* const typeInfo
  )
  {
    typeInfo->AddField<bool>(
      "CollideSurface",
      offsetof(RProjectileBlueprintPhysics, CollideSurface),
      3,
      "Whether to check the projectile for collisions against terrain/water"
    );
    typeInfo->AddField<bool>(
      "CollideEntity",
      offsetof(RProjectileBlueprintPhysics, CollideEntity),
      3,
      "Whether to check the projectile for collisions against other entities"
    );
    typeInfo->AddField<bool>(
      "TrackTarget",
      offsetof(RProjectileBlueprintPhysics, TrackTarget),
      3,
      "True if projectile should turn to track its target"
    );
    typeInfo->AddField<bool>(
      "VelocityAlign",
      offsetof(RProjectileBlueprintPhysics, VelocityAlign),
      3,
      "True if projectile should always face the direction its moving"
    );
    typeInfo->AddField<bool>(
      "StayUpright",
      offsetof(RProjectileBlueprintPhysics, StayUpright),
      3,
      "True if projectile should always remain upright"
    );
    typeInfo->AddField<bool>(
      "LeadTarget",
      offsetof(RProjectileBlueprintPhysics, LeadTarget),
      3,
      "Whether projectiles should lead their target. Applies only to tracking projectiles."
    );
    typeInfo->AddField<bool>(
      "StayUnderwater",
      offsetof(RProjectileBlueprintPhysics, StayUnderwater),
      3,
      "Whether projectiles should try to stay underwater. Applies only to tracking projectiles."
    );
    typeInfo->AddField<bool>(
      "UseGravity",
      offsetof(RProjectileBlueprintPhysics, UseGravity),
      3,
      "True if the projectile is initially affected by gravity."
    );
    typeInfo->AddField<float>(
      "DetonateAboveHeight",
      offsetof(RProjectileBlueprintPhysics, DetonateAboveHeight),
      3,
      "Projectile will detonate when going above this height above ground."
    );
    typeInfo->AddField<float>(
      "DetonateBelowHeight",
      offsetof(RProjectileBlueprintPhysics, DetonateBelowHeight),
      3,
      "Projectile will detonate when dipping under this height above ground."
    );
    typeInfo->AddField<float>(
      "TurnRate",
      offsetof(RProjectileBlueprintPhysics, TurnRate),
      3,
      "Max turn rate for the projectile, in degrees per second. Applies only to tracking and velocity-aligned "
      "projectiles."
    );
    typeInfo->AddField<float>(
      "TurnRateRange", offsetof(RProjectileBlueprintPhysics, TurnRateRange), 3, "Random variation around TurnRate"
    );
    typeInfo->AddField<float>(
      "Lifetime", offsetof(RProjectileBlueprintPhysics, Lifetime), 3, "Numbers of seconds I'm alive"
    );
    typeInfo->AddField<float>(
      "LifetimeRange", offsetof(RProjectileBlueprintPhysics, LifetimeRange), 3, "Random variation around Lifetime"
    );
    typeInfo->AddField<float>(
      "InitialSpeed", offsetof(RProjectileBlueprintPhysics, InitialSpeed), 3, "Initial speed for the projectile."
    );
    typeInfo->AddField<float>(
      "InitialSpeedRange",
      offsetof(RProjectileBlueprintPhysics, InitialSpeedRange),
      3,
      "Random variation around InitialSpeed"
    );
    typeInfo->AddField<float>(
      "MaxSpeed", offsetof(RProjectileBlueprintPhysics, MaxSpeed), 3, "Maximum speed for the Projectile"
    );
    typeInfo->AddField<float>(
      "MaxSpeedRange", offsetof(RProjectileBlueprintPhysics, MaxSpeedRange), 3, "Random variation around MaxSpeed"
    );
    typeInfo->AddField<float>(
      "Acceleration", offsetof(RProjectileBlueprintPhysics, Acceleration), 3, "Forward acceleration of the Projectile"
    );
    typeInfo->AddField<float>(
      "AccelerationRange",
      offsetof(RProjectileBlueprintPhysics, AccelerationRange),
      3,
      "Random variation around Acceleration"
    );
    typeInfo->AddField<float>(
      "PositionX", offsetof(RProjectileBlueprintPhysics, PositionX), 3, "Initial Position offset X component"
    );
    typeInfo->AddField<float>(
      "PositionXRange", offsetof(RProjectileBlueprintPhysics, PositionXRange), 3, "Random variation around PositionX"
    );
    typeInfo->AddField<float>(
      "PositionY", offsetof(RProjectileBlueprintPhysics, PositionY), 3, "Initial Position offset Y component"
    );
    typeInfo->AddField<float>(
      "PositionYRange", offsetof(RProjectileBlueprintPhysics, PositionYRange), 3, "Random variation around PositionY"
    );
    typeInfo->AddField<float>(
      "PositionZ", offsetof(RProjectileBlueprintPhysics, PositionZ), 3, "Initial Position offset Z component"
    );
    typeInfo->AddField<float>(
      "PositionZRange", offsetof(RProjectileBlueprintPhysics, PositionZRange), 3, "Random variation around PositionZ"
    );
    typeInfo->AddField<float>(
      "DirectionX", offsetof(RProjectileBlueprintPhysics, DirectionX), 3, "Initial Direction X component"
    );
    typeInfo->AddField<float>(
      "DirectionXRange", offsetof(RProjectileBlueprintPhysics, DirectionXRange), 3, "Random variation around DirectionX"
    );
    typeInfo->AddField<float>(
      "DirectionY", offsetof(RProjectileBlueprintPhysics, DirectionY), 3, "Initial Direction Y component"
    );
    typeInfo->AddField<float>(
      "DirectionYRange", offsetof(RProjectileBlueprintPhysics, DirectionYRange), 3, "Random variation around DirectionY"
    );
    typeInfo->AddField<float>(
      "DirectionZ", offsetof(RProjectileBlueprintPhysics, DirectionZ), 3, "Initial Direction Z component"
    );
    typeInfo->AddField<float>(
      "DirectionZRange", offsetof(RProjectileBlueprintPhysics, DirectionZRange), 3, "Random variation around DirectionZ"
    );
    typeInfo->AddField<float>(
      "RotationalVelocity",
      offsetof(RProjectileBlueprintPhysics, RotationalVelocity),
      3,
      "rotation rate in random direction"
    );
    typeInfo->AddField<float>(
      "RotationalVelocityRange",
      offsetof(RProjectileBlueprintPhysics, RotationalVelocityRange),
      3,
      "range rotation rate in random direction"
    );
    typeInfo->AddField<int>(
      "MinBounceCount",
      offsetof(RProjectileBlueprintPhysics, MinBounceCount),
      3,
      "Minimum times to bounce on terrain before impact"
    );
    typeInfo->AddField<int>(
      "MaxBounceCount",
      offsetof(RProjectileBlueprintPhysics, MaxBounceCount),
      3,
      "Maximum times to bounce on terrain before impact"
    );
    typeInfo->AddField<float>(
      "BounceVelDamp",
      offsetof(RProjectileBlueprintPhysics, BounceVelDamp),
      3,
      "Bounce velocity dampening. .75 loses 75% velocity, def: 0.5f"
    );
    typeInfo->AddField<bool>(
      "DestroyOnWater",
      offsetof(RProjectileBlueprintPhysics, DestroyOnWater),
      3,
      "Destroy this entity if it touches water"
    );
    typeInfo->AddField<float>(
      "MaxZigZag", offsetof(RProjectileBlueprintPhysics, MaxZigZag), 3, "Max amount of zig-zag deflection"
    );
    typeInfo->AddField<float>(
      "ZigZagFrequency",
      offsetof(RProjectileBlueprintPhysics, ZigZagFrequency),
      3,
      "Frequency of zig-zag directional changes in seconds"
    );
    typeInfo->AddField<bool>(
      "RealisticOrdinance",
      offsetof(RProjectileBlueprintPhysics, RealisticOrdinance),
      3,
      "Realistic free fall ordinance type weapon"
    );
    typeInfo->AddField<bool>(
      "StraightDownOrdinance",
      offsetof(RProjectileBlueprintPhysics, StraightDownOrdinance),
      3,
      "bombs that always drop stright down"
    );
  }

  /**
   * Sets `RProjectileBlueprintPhysics` size and publishes physics field
   * metadata.
   */
  void RProjectileBlueprintPhysicsTypeInfo::Init()
  {
    size_ = sizeof(RProjectileBlueprintPhysics);
    scfa::RType::Init();
    AddFields(this);
    Finish();
  }

  void register_RProjectileBlueprintDisplayTypeInfo()
  {
    (void)AcquireRProjectileBlueprintDisplayTypeInfo();
  }

  void register_RProjectileBlueprintEconomyTypeInfo()
  {
    (void)AcquireRProjectileBlueprintEconomyTypeInfo();
  }

  void register_RProjectileBlueprintPhysicsTypeInfo()
  {
    (void)AcquireRProjectileBlueprintPhysicsTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_RProjectileBlueprintDisplayTypeInfo_131585,
  moho::register_RProjectileBlueprintDisplayTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_RProjectileBlueprintEconomyTypeInfo_131585,
  moho::register_RProjectileBlueprintEconomyTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_RProjectileBlueprintPhysicsTypeInfo_131585,
  moho::register_RProjectileBlueprintPhysicsTypeInfo
)
