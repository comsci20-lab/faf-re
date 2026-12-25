// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  enum EJobType : std::int32_t
  {
    JOB_None = 0,
    JOB_Build = 1,
    JOB_Repair = 2,
    JOB_Reclaim = 3,
  };

  class EJobTypeTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Preregisters the enum type descriptor for `EJobType` with the reflection registry.
     */
    EJobTypeTypeInfo();

    ~EJobTypeTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    void AddEnums();
  };

  /**
   * Constructs the static `EJobTypeTypeInfo` descriptor in place and returns
   * it; construction preregisters `EJobType` with the reflection registry.
   */
  [[nodiscard]] scfa::REnumType* preregister_EJobTypeTypeInfo();
} // namespace moho
