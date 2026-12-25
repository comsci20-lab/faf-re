// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class IAiReconDBTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters `IAiReconDB` RTTI into the reflection lookup table.
     */
    IAiReconDBTypeInfo();

    /**
     * Destroys the type-info instance through `scfa::RType` teardown and frees
     * memory when the scalar-delete flag is set.
     */
    ~IAiReconDBTypeInfo() override;

    /**
     * Returns the reflection name string for the IAiReconDB interface.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Configures IAiReconDB reflected size and finalizes RType registration.
     */
    void Init() override;
  };

  /**
   * Constructs the `IAiReconDBTypeInfo` helper and installs process-exit
   * cleanup.
   */
  void register_IAiReconDBTypeInfo();
} // namespace moho
