// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  enum EResourceType : std::int32_t
  {
    RESTYPE_None = 0,
    RESTYPE_Mass = 1,
    RESTYPE_Hydrocarbon = 2,
    RESTYPE_Max = 3,
  };

  class EResourceTypeTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Preregisters this type descriptor under `typeid(EResourceType)` so
     * `scfa::LookupRType` can find it later.
     */
    EResourceTypeTypeInfo();

    ~EResourceTypeTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    void AddEnums();
  };

  /**
   * Constructs the global `EResourceTypeTypeInfo` descriptor.
   */
  void register_EResourceTypeTypeInfo();
} // namespace moho
