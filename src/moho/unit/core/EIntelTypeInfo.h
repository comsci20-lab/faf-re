// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  enum EIntel : std::int32_t
  {
    INTEL_None = 0,
    INTEL_Vision = 1,
    INTEL_WaterVision = 2,
    INTEL_Radar = 3,
    INTEL_Sonar = 4,
    INTEL_Omni = 5,
    INTEL_RadarStealthField = 6,
    INTEL_SonarStealthField = 7,
    INTEL_CloakField = 8,
    INTEL_Jammer = 9,
    INTEL_Spoof = 10,
    INTEL_Cloak = 11,
    INTEL_RadarStealth = 12,
    INTEL_SonarStealth = 13,
  };

  class EIntelTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Preregisters the enum type descriptor for `EIntel` with the reflection registry.
     */
    EIntelTypeInfo();

    ~EIntelTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    void AddEnums();
  };

  /**
   * Runs `EIntel` typeinfo preregistration.
   */
  void register_EIntelTypeInfo();
} // namespace moho
