// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class SMinMaxFloatTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for `SMinMax<float>`.
     */
    SMinMaxFloatTypeInfo();

    ~SMinMaxFloatTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  class SMinMaxUint32TypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for `SMinMax<uint32_t>`.
     */
    SMinMaxUint32TypeInfo();

    ~SMinMaxUint32TypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };
} // namespace moho
