// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// Engine helpers around moho::math::AxisAlignedBox3f: the bounds of an oriented
// box, the empty box (`moho::Empty<T>()`), and the ray slab clip of the spatial
// shards. Defined in AxisAlignedBounds.cpp.
#include "moho/math/AxisAlignedBox3.h"
#include "moho/math/Box3.h"

namespace moho
{
  [[nodiscard]] moho::math::AxisAlignedBox3f AxisAlignedBoundsFromBox(const moho::math::Box3f& box) noexcept;

  template <class T>
  [[nodiscard]] const T& Empty();

  template <>
  [[nodiscard]] const moho::math::AxisAlignedBox3f& Empty<moho::math::AxisAlignedBox3f>();

  /**
   * Ray slab-clip state used by spatial-shard ray queries.
   */
  struct RaySlabState
  {
    float originX{0.0f};
    float originY{0.0f};
    float originZ{0.0f};
    float dirX{0.0f};
    float dirY{0.0f};
    float dirZ{0.0f};
    float tEnter{0.0f};
    float tExit{0.0f};
  };

  /**
   * Clips the `[tEnter, tExit]` interval in `state` against the AABB along each axis (slab method). For each axis where
   * the direction component is non-degenerate.
   */
  [[nodiscard]] bool RayBoxSlabClip(RaySlabState& state, const moho::math::AxisAlignedBox3f& box) noexcept;
} // namespace moho
