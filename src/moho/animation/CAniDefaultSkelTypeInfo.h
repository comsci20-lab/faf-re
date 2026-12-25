// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAniDefaultSkelTypeInfo : public scfa::RType
  {
  public:
    ~CAniDefaultSkelTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Initializes reflection metadata for `CAniDefaultSkel` and registers
     * `CAniSkel` as base metadata.
     */
    void Init() override;

    /**
     * Registers `CAniSkel` as this type's reflected base at offset 0.
     */
    static void AddBase_CAniSkel(scfa::RType* typeInfo);
  };

  /**
   * Constructs/preregisters startup RTTI metadata for `CAniDefaultSkel`.
   */
  [[nodiscard]] scfa::RType* preregister_CAniDefaultSkelTypeInfo();

  /**
   * Preregisters `CAniDefaultSkel` RTTI.
   */
  void register_CAniDefaultSkelTypeInfo();
} // namespace moho
