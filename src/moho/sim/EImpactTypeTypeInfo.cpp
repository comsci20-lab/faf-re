// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/EImpactTypeTypeInfo.h"

#include <utility>
#include <cstdlib>
#include <cstdint>
#include <new>
#include <typeinfo>

#include "moho/entity/Entity.h"
#include "moho/sim/Sim.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  bool gEImpactTypeTypeInfoPreregistered = false;

  /**
   * Default-constructs the `scfa::SerHelperBase` base and binds the
   * load/save callback fields (vtable slot 0 `Init()` dispatched later by
   * `scfa::SerHelperBase::InitNewHelpers`). The previous raw-struct stand-in
   * for this helper required an explicit
   * `register_EImpactTypePrimitiveSerializer()` call from a bootstrap
   * struct to run its equivalent logic; the real binary never does that --
   * the global's own dynamic initializer is the entire registration.
   *
   * Doxygen block on `scfa::PrimitiveSerHelper` in Reflection.h.
   *
   * It is not: per `vtable_writers`, the same distinct ~50-instantiation
   * template family flagged on `EAlliance`'s conversion, out of scope here.
   */
  scfa::PrimitiveSerHelper<moho::EImpactType, int> gEImpactTypePrimitiveSerializer;

  [[nodiscard]] moho::EImpactTypeTypeInfo* AcquireEImpactTypeTypeInfo()
  {
    static moho::EImpactTypeTypeInfo sInstance;
    return &sInstance;
  }

  [[nodiscard]] scfa::REnumType* ConstructEImpactTypeTypeInfoInternal()
  {
    auto* const typeInfo = AcquireEImpactTypeTypeInfo();
    if (!gEImpactTypeTypeInfoPreregistered) {
      scfa::PreRegisterRType(typeid(moho::EImpactType), typeInfo);
      gEImpactTypeTypeInfoPreregistered = true;
    }

    return typeInfo;
  }
} // namespace

namespace moho
{
  EImpactType ENT_GetImpactType(
    Sim* const sim,
    Entity* const entity,
    const moho::math::Vector3f& hitPosition
  )
  {
    static constexpr std::uint32_t kShieldEntityMask = 0xF0000000u;
    static constexpr std::uint32_t kShieldEntityTag = 0x40000000u;

    const STIMap* const mapData = sim->mMapData;
    const float waterElevation =
      mapData->GetWaterElevationAt(hitPosition.x, hitPosition.z); // Added in our engine implementation: per position

    if (waterElevation > hitPosition.y) {
      if (entity == nullptr) {
        return IMPACT_Underwater;
      }

      if (entity->IsUnit() != nullptr) {
        return IMPACT_UnitUnderwater;
      }

      if (entity->IsProjectile() != nullptr) {
        return IMPACT_ProjectileUnderwater;
      }

      if ((entity->id_ & kShieldEntityMask) == kShieldEntityTag) {
        return IMPACT_Shield;
      }

      return IMPACT_Underwater;
    }

    if (entity == nullptr) {
      return IMPACT_Air;
    }

    if (entity->IsUnit() != nullptr) {
      return (entity->mVarDat.mLayerMask == LAYER_Air) ? IMPACT_UnitAir : IMPACT_Unit;
    }

    if (entity->IsProjectile() != nullptr) {
      return IMPACT_Projectile;
    }

    if (entity->IsProp() != nullptr) {
      return IMPACT_Prop;
    }

    if ((entity->id_ & kShieldEntityMask) == kShieldEntityTag) {
      return IMPACT_Shield;
    }

    return IMPACT_Air;
  }

  const char* ENT_GetImpactTypeString(
    const EImpactType impactType
  )
  {
    switch (impactType) {
    case IMPACT_Terrain:
      return "Terrain";
    case IMPACT_Water:
      return "Water";
    case IMPACT_Air:
      return "Air";
    case IMPACT_Underwater:
      return "Underwater";
    case IMPACT_Projectile:
      return "Projectile";
    case IMPACT_ProjectileUnderwater:
      return "ProjectileUnderwater";
    case IMPACT_Prop:
      return "Prop";
    case IMPACT_Shield:
      return "Shield";
    case IMPACT_Unit:
      return "Unit";
    case IMPACT_UnitAir:
      return "UnitAir";
    case IMPACT_UnitUnderwater:
      return "UnitUnderwater";
    default:
      return "Unknown";
    }
  }

  EImpactTypeTypeInfo::~EImpactTypeTypeInfo() = default;

  const char* EImpactTypeTypeInfo::GetName() const
  {
    return "EImpactType";
  }

  void EImpactTypeTypeInfo::Init()
  {
    size_ = sizeof(EImpactType);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void EImpactTypeTypeInfo::AddEnums()
  {
    mPrefix = "IMPACT_";
    AddEnum(StripPrefix("IMPACT_Invalid"), std::to_underlying(IMPACT_Invalid));
    AddEnum(StripPrefix("IMPACT_Terrain"), std::to_underlying(IMPACT_Terrain));
    AddEnum(StripPrefix("IMPACT_Water"), std::to_underlying(IMPACT_Water));
    AddEnum(StripPrefix("IMPACT_Air"), std::to_underlying(IMPACT_Air));
    AddEnum(StripPrefix("IMPACT_Underwater"), std::to_underlying(IMPACT_Underwater));
    AddEnum(StripPrefix("IMPACT_Projectile"), std::to_underlying(IMPACT_Projectile));
    AddEnum(StripPrefix("IMPACT_ProjectileUnderwater"), std::to_underlying(IMPACT_ProjectileUnderwater));
    AddEnum(StripPrefix("IMPACT_Prop"), std::to_underlying(IMPACT_Prop));
    AddEnum(StripPrefix("IMPACT_Shield"), std::to_underlying(IMPACT_Shield));
    AddEnum(StripPrefix("IMPACT_Unit"), std::to_underlying(IMPACT_Unit));
    AddEnum(StripPrefix("IMPACT_UnitAir"), std::to_underlying(IMPACT_UnitAir));
    AddEnum(StripPrefix("IMPACT_UnitUnderwater"), std::to_underlying(IMPACT_UnitUnderwater));
  }

  void register_EImpactTypeTypeInfo()
  {
    (void)ConstructEImpactTypeTypeInfoInternal();
  }
} // namespace moho

namespace
{
  struct EImpactTypeTypeInfoBootstrap
  {
    EImpactTypeTypeInfoBootstrap()
    {
      (void)moho::register_EImpactTypeTypeInfo();
    }
  };

  [[maybe_unused]] EImpactTypeTypeInfoBootstrap gEImpactTypeTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_EImpactTypeTypeInfo_c2a1f9,
  moho::register_EImpactTypeTypeInfo
)

SCFA_PREREGISTER_INIT(
  ConstructEImpactTypeTypeInfoInternal_c2a1f9,
  ConstructEImpactTypeTypeInfoInternal
)
