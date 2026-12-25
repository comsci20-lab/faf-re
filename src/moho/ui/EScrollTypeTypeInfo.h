// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  enum EScrollType : std::int32_t
  {
    SCROLLTYPE_None = 0,
    SCROLLTYPE_PingPong = 1,
    SCROLLTYPE_Manual = 2,
    SCROLLTYPE_MotionDerived = 3,
  };

  class EScrollTypeTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Preregisters the reflected `EScrollType` enum metadata.
     */
    EScrollTypeTypeInfo();

    ~EScrollTypeTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    void AddEnums();
  };

  /**
   * Constructs the static `EScrollTypeTypeInfo` descriptor in place and returns
   * it; construction preregisters `EScrollType` with the reflection registry.
   */
  [[nodiscard]] scfa::REnumType* preregister_EScrollTypeTypeInfo();
} // namespace moho
