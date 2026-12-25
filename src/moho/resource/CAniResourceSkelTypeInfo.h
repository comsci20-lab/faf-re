// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAniResourceSkelTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `CAniResourceSkel`.
     */
    CAniResourceSkelTypeInfo();

    ~CAniResourceSkelTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Initializes reflection metadata for `CAniResourceSkel` and registers
     * `CAniSkel` as the single base type.
     */
    void Init() override;

    /**
     * Registers `CAniSkel` as this type's reflected base at offset 0.
     */
    static void AddBase_CAniSkel(scfa::RType* typeInfo);
  };

  /**
   * Materializes and startup-registers `CAniResourceSkelTypeInfo`.
   */
  void register_CAniResourceSkelTypeInfo();
} // namespace moho
