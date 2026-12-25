// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAiBuilderImplTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters `CAiBuilderImpl` RTTI so lookup resolves to this type
     * helper.
     */
    CAiBuilderImplTypeInfo();

    ~CAiBuilderImplTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  /**
   * Constructs startup-owned `CAiBuilderImplTypeInfo` storage and installs
   * process-exit cleanup.
   */
  void register_CAiBuilderImplTypeInfo();

  /**
   * Constructs/preregisters reflection metadata for
   * `std::map<unsigned int,moho::RUnitBlueprint const *>`.
   */
  [[nodiscard]] scfa::RType* preregister_CAiBuilderRebuildMapTypeInfo();

  /**
   * Preregisters builder rebuild-map RTTI and installs process-exit cleanup.
   */
  void register_CAiBuilderRebuildMapTypeInfo();

} // namespace moho
