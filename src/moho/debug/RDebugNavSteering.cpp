// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/debug/RDebugNavSteering.h"

#include <cstdint>

#include "moho/debug/RDebugOverlayReflectionHelpers.h"
#include "moho/entity/EntityDb.h"
#include "moho/sim/CDebugCanvas.h"
#include "moho/sim/Sim.h"
#include "moho/ui/SDebugLine.h"
#include "moho/unit/CUnitMotion.h"
#include "moho/unit/core/Unit.h"

namespace
{
  constexpr std::uint32_t kSteeringLineColor = 0xFF0000FFu;

} // namespace

namespace moho
{
  scfa::RType* RDebugNavSteering::sType = nullptr;

  /**
   * Initializes the steering-overlay vtable lane and inherited intrusive
   * debug-overlay links.
   */
  RDebugNavSteering::RDebugNavSteering() = default;

  scfa::RType* RDebugNavSteering::GetClass() const
  {
    return debug_reflection::ResolveObjectType<RDebugNavSteering>(sType);
  }

  scfa::RRef RDebugNavSteering::GetDerivedObjectRef()
  {
    return debug_reflection::MakeRef(this, GetClass());
  }

  RDebugNavSteering::~RDebugNavSteering() = default;

  void RDebugNavSteering::Tick(
    Sim* const sim
  )
  {
    if (sim == nullptr || sim->mEntityDB == nullptr) {
      return;
    }

    CDebugCanvas* const debugCanvas = sim->GetDebugCanvas();
    if (debugCanvas == nullptr) {
      return;
    }

    CEntityDbAllUnitsNode* node = sim->mEntityDB->AllUnitsEnd(0u);
    CEntityDbAllUnitsNode* const endNode = sim->mEntityDB->AllUnitsEnd();
    while (node != endNode) {
      Unit* const unit = EntityDB::UnitFromAllUnitsNode(node);
      if (unit == nullptr) {
        break;
      }

      CUnitMotion* const unitMotion = unit->UnitMotion;
      if (unitMotion != nullptr) {
        SDebugLine line{};
        line.p0 = unit->GetPosition();
        line.p1 = unitMotion->mTargetPosition;
        line.depth0 = static_cast<std::int32_t>(kSteeringLineColor);
        line.depth1 = static_cast<std::int32_t>(kSteeringLineColor);
        debugCanvas->DebugDrawLine(line);
      }

      node = EntityDB::NextAllUnitsNode(node);
    }
  }
} // namespace moho
