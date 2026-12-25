// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/Vector.h"

namespace moho
{
  struct RMeshBlueprintLOD;

  class RMeshBlueprintLODTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RMeshBlueprintLOD`.
     */
    RMeshBlueprintLODTypeInfo();

    ~RMeshBlueprintLODTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RMeshBlueprintLOD` size, initializes base reflection state,
     * publishes LOD field descriptors, and finalizes the descriptor.
     */
    void Init() override;

  private:
    /**
     * Publishes reflected LOD field metadata with version/descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  /**
   * Materializes and startup-registers `RMeshBlueprintLODTypeInfo`, then
   * installs process-exit cleanup.
   */
  void register_RMeshBlueprintLODTypeInfo();

  /**
   * Constructs/preregisters RTTI for `fa::vector<RMeshBlueprintLOD>`.
   */
  [[nodiscard]] scfa::RType* preregister_VectorRMeshBlueprintLODType();

  /**
   * Registers `vector<RMeshBlueprintLOD>` reflection and installs process-exit
   * teardown.
   */
  void register_VectorRMeshBlueprintLODType();
} // namespace moho
