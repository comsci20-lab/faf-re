// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class IAiSteeringTypeInfo : public scfa::RType
  {
  public:
    ~IAiSteeringTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  /**
   * Registers the `IAiSteering` RTTI type-info object and installs process-exit
   * cleanup.
   */
  void register_IAiSteeringTypeInfo();
} // namespace moho
