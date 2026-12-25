// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class ReconBlipTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters `ReconBlip` RTTI into the reflection lookup table.
     */
    ReconBlipTypeInfo();

    /**
     * Scalar deleting destructor thunk for ReconBlipTypeInfo.
     */
    ~ReconBlipTypeInfo() override;

    /**
     * Returns the reflection type label for ReconBlip.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets ReconBlip size metadata, registers Entity as reflected base,
     * and finalizes the reflected type.
     */
    void Init() override;

  private:
    /**
     * Adds Entity base metadata to the ReconBlip type.
     */
    static void AddBase_Entity(scfa::RType* typeInfo);
  };

  /**
   * Constructs the `ReconBlipTypeInfo` helper and installs process-exit
   * cleanup.
   */
  void register_ReconBlipTypeInfo();

  /**
   * Constructs/preregisters RTTI for `SPerArmyReconInfo`.
   */
  [[nodiscard]] scfa::RType* preregister_SPerArmyReconInfoTypeInfo();

  /**
   * Registers `SPerArmyReconInfo` RTTI and installs process-exit cleanup.
   */
  void register_SPerArmyReconInfoTypeInfo();

  /**
   * Constructs/preregisters reflection metadata for
   * `fa::vector<SPerArmyReconInfo>`.
   */
  [[nodiscard]] scfa::RType* preregister_RVectorType_SPerArmyReconInfo();

  /**
   * Registers `vector<SPerArmyReconInfo>` reflection metadata and installs
   * process-exit cleanup.
   */
  void register_RVectorType_SPerArmyReconInfo();
} // namespace moho
