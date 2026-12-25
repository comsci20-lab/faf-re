// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/math/Vector3.h"

namespace moho
{
  /**
   * Shared prefix used by proximity/intel watch handles stored by Entity.
   *
   * Prefix layout evidence:
   *
   * Concrete RTTI-backed implementations:
   * - CIntelPosHandle (size 0x24)
   * - CIntelCounterHandle (size 0x30)
   */
  class EntityPositionWatchEntry
  {
  public:
    /**
     * VTable slot 0.
     *
     * Concrete bodies:
     */
    virtual void AddViz() = 0;

    /**
     * VTable slot 1.
     *
     * Concrete bodies:
     */
    virtual void SubViz() = 0;

    /**
     * VTable slot 2.
     *
     * Concrete bodies:
     */
    virtual void Destroy(int shouldDelete) = 0;

    moho::math::Vector3f mLastPos;
    std::uint32_t mRadius;
    std::int32_t mLastTickUpdated;
    std::uint8_t mEnabled;
  };

} // namespace moho
