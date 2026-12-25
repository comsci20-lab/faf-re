// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class SReconKeyTypeInfo : public scfa::RType
  {
  public:
    /**
     * Releases reflected base/field vectors and runs scalar-delete thunk lane.
     */
    ~SReconKeyTypeInfo() override;

    /**
     * Returns reflection type name for `SReconKey`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflection payload size and finalizes `scfa::RType` init path.
     */
    void Init() override;
  };

  /**
   * Preregisters `SReconKey` RTTI.
   */
  void register_SReconKeyTypeInfo();

} // namespace moho
