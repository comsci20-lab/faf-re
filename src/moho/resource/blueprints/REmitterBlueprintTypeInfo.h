// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class REmitterBlueprintTypeInfo final : public scfa::RType
  {
  public:
    REmitterBlueprintTypeInfo();

    ~REmitterBlueprintTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

    /**
     * Registers `REffectBlueprint` as this type's reflected base at offset 0.
     */
    static void AddBase_REffectBlueprint(scfa::RType* typeInfo);

    static void AddFields(scfa::RType* typeInfo);

    /**
     * Placement-constructs one `REmitterBlueprint` in caller storage and
     * returns a typed reflection ref.
     */
    static scfa::RRef CtrRef(void* objectMemory);
  };

  void register_REmitterBlueprintTypeInfo();
} // namespace moho
