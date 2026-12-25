// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CEffectManagerImplTypeInfo : public scfa::RType
  {
  public:
    ~CEffectManagerImplTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets `CEffectManagerImpl` object size metadata, registers
     * `IEffectManager` as the base reflection field, and finalizes RTTI.
     */
    void Init() override;

  private:
    /**
     * Adds base-type metadata for `IEffectManager` at subobject offset `0`.
     */
    static void AddBase_IEffectManager(scfa::RType* typeInfo);
  };
} // namespace moho
