// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class RMeshBlueprintTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for `RMeshBlueprint`.
     */
    RMeshBlueprintTypeInfo();

    ~RMeshBlueprintTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RMeshBlueprint` size, registers `RBlueprint` base metadata, and
     * publishes mesh-blueprint fields.
     */
    void Init() override;

  private:
    /**
     * Adds `RBlueprint` as the reflected base class lane.
     */
    static void AddBaseRBlueprint(scfa::RType* typeInfo);

    /**
     * Registers mesh-blueprint field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  /**
   * Materializes and startup-registers `RMeshBlueprintTypeInfo`.
   */
  void register_RMeshBlueprintTypeInfo();
} // namespace moho
