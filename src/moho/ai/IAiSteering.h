// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "moho/math/Vector3.h"

namespace scfa
{
  class RType;
}

namespace moho
{
  class CUnitMotion;
  class CAiPathSpline;
  struct SCollisionInfo;
  enum ECollisionType : std::int32_t;

  class IAiSteering
  {
  public:
    /**
     * Initializes the IAiSteering interface base lane for derived steering
     * implementations; the second constructor lane is an equivalent alias.
     */
    IAiSteering();

    virtual ~IAiSteering();

    /**
     * Replaces active steering waypoints and refreshes path-follow state.
     */
    virtual CUnitMotion* SetWaypoints(const moho::math::Vector3f* waypoints, int waypointCount) = 0;

    /**
     * Copies the current waypoint buffer into `outWaypoints` and returns count.
     */
    virtual int GetWaypoints(moho::math::Vector3f* outWaypoints) const = 0;

    /**
     * Returns the active target waypoint (or zero vector when no waypoints).
     */
    virtual moho::math::Vector3f GetWaypoint() const = 0;

    /**
     * Returns true when steering consumed all queued waypoints.
     */
    virtual bool IsDone() const = 0;

    /**
     * Returns mutable collision-avoidance state used by steering tick logic.
     */
    virtual SCollisionInfo* GetColInfo() = 0;

    /**
     * Stores the latest collision reaction type and steering target position.
     */
    virtual void SetCol(ECollisionType type, const moho::math::Vector3f& position) = 0;

    /**
     * Returns the current path-spline object.
     */
    virtual CAiPathSpline* GetPath() = 0;

    /**
     * Updates "top-speed source #1" flag and applies composed top-speed policy.
     */
    virtual void CalcAtTopSpeed1(bool enabled) = 0;

    /**
     * Updates "top-speed source #2" flag and applies composed top-speed policy.
     */
    virtual void CalcAtTopSpeed2(bool enabled) = 0;

    /**
     * Selects whether top-speed policy comes from source #1 or source #2 flag.
     */
    virtual void UseTopSpeed(bool enabled) = 0;

    /**
     * Stops active path-following and clears movement state.
     */
    virtual void Stop() = 0;

  public:
    static scfa::RType* sType;
  };
} // namespace moho
