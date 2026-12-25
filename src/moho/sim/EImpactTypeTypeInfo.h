// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "moho/math/Vector3f.h"

namespace moho
{
  class Entity;
  class Sim;

  /**
   * Owns the reflected enum descriptor for `EImpactType`.
   */
  enum EImpactType : std::int32_t
  {
    IMPACT_Invalid = 0,
    IMPACT_Terrain = 1,
    IMPACT_Water = 2,
    IMPACT_Air = 3,
    IMPACT_Underwater = 4,
    IMPACT_Projectile = 5,
    IMPACT_ProjectileUnderwater = 6,
    IMPACT_Prop = 7,
    IMPACT_Shield = 8,
    IMPACT_Unit = 9,
    IMPACT_UnitAir = 10,
    IMPACT_UnitUnderwater = 11,
  };

  /**
   * Resolves impact classification from hit position vs waterline and optional
   * collided-entity runtime type/layer lanes.
   */
  [[nodiscard]] EImpactType ENT_GetImpactType(Sim* sim, Entity* entity, const moho::math::Vector3f& hitPosition);

  /**
   * Converts an impact type enum into its canonical debug/script label.
   */
  [[nodiscard]] const char* ENT_GetImpactTypeString(EImpactType impactType);

  /**
   * Owns reflected metadata for the `EImpactType` enum.
   */
  class EImpactTypeTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Scalar deleting-destructor lane for the `EImpactType` enum descriptor.
     */
    ~EImpactTypeTypeInfo() override;

    /**
     * Returns the reflected type label for `EImpactType`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes the enum width, installs values, and finalizes metadata.
     */
    void Init() override;

  private:
    /**
     * Registers the `IMPACT_` enum names and values.
     */
    void AddEnums();
  };

  /**
   * Runs `EImpactType` typeinfo preregistration.
   */
  void register_EImpactTypeTypeInfo();
} // namespace moho
