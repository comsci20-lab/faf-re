// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstdint>

#include "scfa/core/containers/FastVector.h"
#include "moho/math/AxisAlignedBox3.h"
#include "moho/math/Box3.h"
#include "moho/math/Plane3.h"
#include "moho/math/Sphere3.h"

namespace moho
{
  class CGeomSolid3
  {
  public:
    CGeomSolid3() = default;

    /**
     * Builds six clipping planes from one oriented box center/axis/extent
     * representation.
     */
    explicit CGeomSolid3(const moho::math::Box3f& box);

    /**
     * Rebinds this solid to inline storage and deep-copies all clipping planes.
     */
    CGeomSolid3(const CGeomSolid3& rhs);

    /**
     * Replaces this solid's plane list with rhs while preserving existing
     * allocation when capacity is sufficient.
     */
    CGeomSolid3& operator=(const CGeomSolid3& rhs);

    CGeomSolid3(CGeomSolid3&&) = default;
    CGeomSolid3& operator=(CGeomSolid3&&) = default;

    /**
     * Resizes the clipping plane array and fills appended entries with
     * `fillPlane`.
     */
    void ResizePlanes(std::uint32_t planeCount, const moho::math::Plane3f& fillPlane);

    scfa::core::FastVectorN<moho::math::Plane3f, 6> planes_;

    /**
     * Returns true when the AABB is not wholly outside any clipping plane.
     */
    [[nodiscard]] bool Intersects(const moho::math::AxisAlignedBox3f& bounds) const;

    /**
     * Projects this solid into the oriented-box basis and tests against an
     * axis-aligned box in that local space.
     */
    [[nodiscard]] bool Intersects(const moho::math::Box3f& box) const;

    /**
     * Returns true when the sphere center stays within all clipping planes by
     * at most its radius.
     */
    [[nodiscard]] bool Intersects(const moho::math::Sphere3f& sphere) const;

    /**
     * Plane-mask variant of AABB intersection; clears mask bits for planes
     * where the box is fully inside and early-outs on first outside plane.
     */
    [[nodiscard]] bool Intersects(const moho::math::AxisAlignedBox3f& bounds, std::uint32_t* activePlaneMask) const;
  };
} // namespace moho
