// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class SAiReservedTransportBoneTypeInfo : public scfa::RType
  {
  public:
    ~SAiReservedTransportBoneTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  /**
   * Registers `SAiReservedTransportBone` type-info.
   */
  void register_SAiReservedTransportBoneTypeInfo();
} // namespace moho
