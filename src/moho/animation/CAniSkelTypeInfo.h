// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAniSkelTypeInfo : public scfa::RType
  {
  public:
    ~CAniSkelTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Initializes reflection metadata for `CAniSkel` (`sizeof = 0x2C`).
     */
    void Init() override;
  };

  /**
   * Constructs/preregisters startup RTTI metadata for `CAniSkel`.
   */
  [[nodiscard]] scfa::RType* preregister_CAniSkelTypeInfo();

  /**
   * Preregisters `CAniSkel` RTTI.
   */
  void register_CAniSkelTypeInfo();
} // namespace moho
