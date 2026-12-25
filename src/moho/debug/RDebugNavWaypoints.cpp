// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/debug/RDebugNavWaypoints.h"

#include <cstdint>

#include "moho/ai/IAiSteering.h"
#include "moho/debug/RDebugOverlayReflectionHelpers.h"
#include "moho/entity/EntityDb.h"
#include "moho/sim/CDebugCanvas.h"
#include "moho/sim/Sim.h"
#include "moho/unit/core/Unit.h"

namespace
{
  constexpr float kWaypointCircleRadius = 0.4f;
  constexpr std::uint32_t kWaypointCircleDepth = 0xFFFF0000u;
  constexpr std::uint32_t kWaypointCirclePrecision = 6u;

  /**
   * Draws one wire-circle marker for each waypoint in the contiguous batch.
   */
  void DrawSteeringWaypoints(
    moho::Sim* const sim,
    const moho::math::Vector3f* const waypoints,
    const int waypointCount
  )
  {
    if (waypointCount <= 0) {
      return;
    }

    moho::CDebugCanvas* const debugCanvas = sim->GetDebugCanvas();

    moho::math::Vector3f up{};
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;

    for (int index = 0; index < waypointCount; ++index) {
      debugCanvas->AddWireCircle(
        up, waypoints[index], kWaypointCircleRadius, kWaypointCircleDepth, kWaypointCirclePrecision
      );
    }
  }

} // namespace

namespace moho
{
  scfa::RType* RDebugNavWaypoints::sType = nullptr;

  /**
   * Initializes the waypoint-overlay vtable lane and inherited intrusive
   * debug-overlay links.
   */
  RDebugNavWaypoints::RDebugNavWaypoints() = default;

  scfa::RType* RDebugNavWaypoints::GetClass() const
  {
    return debug_reflection::ResolveObjectType<RDebugNavWaypoints>(sType);
  }

  scfa::RRef RDebugNavWaypoints::GetDerivedObjectRef()
  {
    return debug_reflection::MakeRef(this, GetClass());
  }

  RDebugNavWaypoints::~RDebugNavWaypoints() = default;

  void RDebugNavWaypoints::Tick(
    Sim* const sim
  )
  {
    if (sim == nullptr || sim->mEntityDB == nullptr) {
      return;
    }

    CEntityDbAllUnitsNode* node = sim->mEntityDB->AllUnitsEnd(0u);
    CEntityDbAllUnitsNode* const endNode = sim->mEntityDB->AllUnitsEnd();
    while (node != endNode) {
      Unit* const unit = EntityDB::UnitFromAllUnitsNode(node);
      if (unit == nullptr) {
        break;
      }

      IAiSteering* const steering = unit->AiSteering;
      if (steering != nullptr) {
        moho::math::Vector3f waypoints[4]{};
        const int waypointCount = steering->GetWaypoints(waypoints);
        DrawSteeringWaypoints(sim, waypoints, waypointCount);
      }

      node = EntityDB::NextAllUnitsNode(node);
    }
  }
} // namespace moho
