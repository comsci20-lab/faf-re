// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/mesh/Mesh.h"

namespace moho
{
  struct ShoreCellPoint2
  {
    float x;
    float z;
  };

  /**
   * Runtime shoreline cell generated from one 2x2 heightfield mask.
   */
  class ShoreCell
  {
  public:
    /**
     * Initializes one shoreline-cell object by setting `mType` to zero, clearing the embedded spatial-db entry lanes,
     * and zeroing all five shoreline point pairs.
     */
    ShoreCell();

    /**
     * Runs one shoreline-cell teardown lane and releases the embedded spatial
     * DB mesh-instance binding when present.
     */
    virtual ~ShoreCell();

    std::uint16_t mType;
    float mCenterX;
    float mCenterZ;
    ShoreCellPoint2 mPoints[5];
    SpatialDBEntry<ShoreCell> mSpatialDbEntry;
    moho::math::AxisAlignedBox3f mBounds;
  };
} // namespace moho
