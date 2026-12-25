// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CFactoryBuildTask;

  /**
   * Type-info owner for `CFactoryBuildTask`.
   */
  class CFactoryBuildTaskTypeInfo final : public scfa::RType
  {
  public:
    [[nodiscard]] const char* GetName() const override;
    void Init() override;

    /**
     * Allocates one `CFactoryBuildTask` and returns a typed reflection ref.
     */
    static scfa::RRef NewRef();

    /**
     * Placement-constructs one `CFactoryBuildTask` in caller storage and
     * returns a typed reflection ref.
     */
    static scfa::RRef CtrRef(void* objectStorage);
  };

  /**
   * Constructs/preregisters the startup `CFactoryBuildTaskTypeInfo`
   * reflection lane.
   */
  [[nodiscard]] scfa::RType* preregister_CFactoryBuildTaskTypeInfo();
} // namespace moho
