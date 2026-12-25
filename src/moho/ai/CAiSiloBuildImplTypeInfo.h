// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAiSiloBuildImplTypeInfo : public scfa::RType
  {
  public:
    ~CAiSiloBuildImplTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;

    /**
     * Registers `IAiSiloBuild` as this type's reflected base at offset 0.
     */
    static void AddBase_IAiSiloBuild(scfa::RType* typeInfo);
  };

  /**
   * Registers `SSiloBuildInfo` RTTI type-info.
   */
  void register_SSiloBuildInfoTypeInfo();

  /**
   * Registers `CAiSiloBuildImpl` RTTI type-info.
   */
  void register_CAiSiloBuildImplTypeInfo();

  /**
   * Registers reflected `std::list<ESiloType>` type-info.
   */
  void register_ESiloTypeListTypeInfo();
} // namespace moho
