// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class ISoundManagerTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters `ISoundManager` reflection type metadata.
     */
    ISoundManagerTypeInfo();

    ~ISoundManagerTypeInfo() override;

    /**
     * Returns reflection type-name literal for `ISoundManager`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Initializes reflection metadata for `ISoundManager` (`sizeof = 0x04`).
     */
    void Init() override;
  };

  /**
   * Forces `ISoundManagerTypeInfo` startup construction and installs `atexit`
   * cleanup.
   */
  void register_ISoundManagerTypeInfo();
} // namespace moho
