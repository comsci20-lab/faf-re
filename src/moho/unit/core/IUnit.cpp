// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/core/IUnit.h"

#include <cstdint>
#include <typeinfo>

#include "scfa/core/reflection/Reflection.h"
#include "moho/render/camera/VTransform.h"
#include "moho/sim/STIMap.h"

using namespace moho;

namespace moho
{
  scfa::RType* IUnit::sType = nullptr;
}

namespace
{
  constexpr std::uint32_t kLayerMaskLandOrSeabed = 0x03u;
  constexpr std::uint32_t kLayerMaskSub = 0x04u;
  constexpr std::uint32_t kLayerMaskWater = 0x08u;
  constexpr std::uint32_t kLayerMaskAirOrOrbit = 0x30u;
} // namespace

/**
 * Initializes the weak-link head lane to null for intrusive weak-pointer
 * ownership and leaves the vtable install to the constructor prologue.
 */
IUnit::IUnit() noexcept
{
  weakLinkHead_ = nullptr;
}

/**
 * Base IUnit downcast hook for const callers; default implementation reports "not a Unit".
 */
Unit const* IUnit::IsUnit() const
{
  return nullptr;
}

/**
 * Base IUnit downcast hook for mutable callers; default implementation reports "not a Unit".
 */
Unit* IUnit::IsUnit()
{
  return nullptr;
}

/**
 * Base IUnit downcast hook for const user-unit checks; default implementation returns null.
 */
UserUnit const* IUnit::IsUserUnit() const
{
  return nullptr;
}

/**
 * Base IUnit downcast hook for mutable user-unit checks; default implementation returns null.
 */
UserUnit* IUnit::IsUserUnit()
{
  return nullptr;
}

/**
 * Computes spawn elevation using layer flags and UnitAttributes::spawnElevationOffset.
 */
float IUnit::CalcSpawnElevation(
  const STIMap* map,
  const ELayer layer,
  const VTransform transform,
  const UnitAttributes& attributes
)
{
  const std::uint32_t layerMask = static_cast<std::uint32_t>(layer);

  if ((layerMask & kLayerMaskLandOrSeabed) != 0u) {
    return map->GetHeightField()->GetElevation(transform.pos_.x, transform.pos_.z);
  }

  if ((layerMask & kLayerMaskWater) != 0u) {
    return map->GetWaterElevationAt(
      transform.pos_.x, transform.pos_.z
    ); // Added in our engine implementation: per position
  }

  if ((layerMask & kLayerMaskSub) != 0u) {
    const float waterSurface =
      map->GetWaterElevationAt(transform.pos_.x, transform.pos_.z); // Added in our engine implementation
    return attributes.spawnElevationOffset + waterSurface;
  }

  if ((layerMask & kLayerMaskAirOrOrbit) != 0u) {
    return map->GetSurface(transform.pos_) + attributes.spawnElevationOffset;
  }

  return 0.0f;
}

namespace moho
{
} // namespace moho
