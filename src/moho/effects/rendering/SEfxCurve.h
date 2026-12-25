// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/containers/FastVector.h"
#include "moho/math/Vector2.h"
#include "moho/math/Vector3.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
  class RRef;
  class RType;
} // namespace scfa

namespace moho
{
  class REmitterBlueprintCurve;

  /**
   * Runtime emitter curve sample set.
   */
  struct SEfxCurve
  {
    static scfa::RType* sType;

    /**
     * Arms `mKeys` on its own two-slot inline window and leaves the two bounds lanes alone, which is
     * the defaulted default constructor of a struct whose only non-trivial member is the vector.
     */
    SEfxCurve() = default;
    SEfxCurve(const SEfxCurve& other);
    SEfxCurve& operator=(const SEfxCurve& other);

    [[nodiscard]]
    static scfa::RType* StaticGetClass();

    /**
     * Loads bounds and key-vector payload from a read archive.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves bounds and key-vector payload to a write archive.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Evaluates one interpolated curve sample at `interp` and applies per-key
     * random spread (Z lane) through the process-global random helper.
     */
    [[nodiscard]] float GetValue(float interp) const;

    moho::math::Vector2f mBoundsMin;
    moho::math::Vector2f mBoundsMax;
    scfa::fastvector_n<moho::math::Vector3f, 2> mKeys;
  };

  /**
   * Recomputes the curve's Y min/max bounds by scanning every key lane.
   * Called across translation units by the curve editor after a key move.
   */
  void RecomputeEmitterCurveYBounds(SEfxCurve& curve);

  /**
   * Returns the key nearest `point` by Euclidean distance over
   * `(time, value)`, or `mKeys.end()` when the curve is empty.
   */
  [[nodiscard]] moho::math::Vector3f* FindNearestCurveKey(SEfxCurve& curve, const moho::math::Vector2f& point);

  /**
   * Erases `[first, last)` from the curve's key vector, shifting the trailing
   * keys down and pulling the end lane back.
   */
  moho::math::Vector3f*
  EraseEmitterCurveKeyRange(moho::math::Vector3f* first, moho::math::Vector3f* last, SEfxCurve& curve);

  /**
   * Inserts one `(x,y,z)` key into a curve in ascending-X order and
   * recomputes the Y bounds from all keys.
   */
  void InsertEmitterCurveKey(SEfxCurve& curve, const moho::math::Vector3f& key);

  /**
   * Rescales all key X lanes to a new `[minX,maxX]` range using the
   * current range ratio, then recomputes Y bounds from retained keys.
   */
  SEfxCurve* RescaleEmitterCurveXRange(SEfxCurve* curve, float minX, float maxX);

  /**
   * Rebuilds runtime curve keys/bounds from one blueprint curve key list,
   * or emits one default key when the source list is empty.
   */
  void BuildEmitterCurveFromBlueprint(SEfxCurve& destination, const REmitterBlueprintCurve& source);
} // namespace moho
