// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/containers/FastVector.h"
#include "legacy/containers/Vector.h"
#include "moho/containers/BVIntSet.h"
#include "moho/render/camera/GeomCamera3.h"
#include "platform/Platform.h"

namespace moho
{
  /**
   * Compact sync mask payload used in CSimDriver::SetSyncFilterMaskA/SetSyncFilterMaskB.
   *
   * `Sim::AdvanceBeat` calls `BVIntSet::GetNext` directly on `mSyncFilter.maskA`,
   * and `CWldSession` builds the payload as a `BVIntSet` before storing it.
   */
  using SSyncFilterMaskBlock = BVIntSet;

  /**
   * `BVIntSet::operator=` would additionally copy the per-instance metadata
   * word.
   */
  void CopySyncFilterMaskPayload(SSyncFilterMaskBlock& target, const SSyncFilterMaskBlock& source);

  /**
   * Sim sync filter state.
   */
  struct SSyncFilter
  {
    int32_t focusArmy = -1;
    fa::vector<GeomCamera3> geoCams;
    uint32_t geoCamVectorAuxWords[3]{};
    SSyncFilterMaskBlock maskA;
    bool optionFlag = false;
    uint8_t optionFlagAuxBytes[0x0F]{};
    SSyncFilterMaskBlock maskB;

    /**
     * Rebinds both fast mask vectors back to inline storage before the
     * compiler-generated member teardown continues with `geoCams`.
     */
    ~SSyncFilter();

    void CopyFrom(const SSyncFilter& source);
  };
} // namespace moho
