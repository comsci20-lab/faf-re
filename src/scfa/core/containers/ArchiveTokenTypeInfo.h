// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace scfa
{
  class ArchiveTokenTypeInfo final : public scfa::REnumType
  {
  public:
    ArchiveTokenTypeInfo();

    ~ArchiveTokenTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    void AddEnums();
  };

  /**
   * Runs preregistration for `ArchiveTokenTypeInfo` and installs exit cleanup.
   */
  void register_ArchiveTokenTypeInfoStartup();
} // namespace scfa
