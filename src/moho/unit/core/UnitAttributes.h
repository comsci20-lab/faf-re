// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/entity/EntityCategoryReflection.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
  class RType;
} // namespace scfa

namespace moho
{
  struct RUnitBlueprint;
  class RRuleGameRulesImpl;

  /**
   * `UnitAttributes` layout.
   */
  struct UnitAttributes
  {
    const RUnitBlueprint* blueprint;
    EntityCategorySet restrictionCategory;
    float spawnElevationOffset; // also written by Unit:SetElevation
    float moveSpeedMult;        // also written by Unit:SetSpeedMult
    float accelerationMult;
    float turnMult;
    float breakOffTriggerMult;
    float breakOffDistanceMult;
    float consumptionPerSecondEnergy;
    float consumptionPerSecondMass;
    float productionPerSecondEnergy;
    float productionPerSecondMass;
    float buildRate;
    float regenRate;
    std::uint32_t commandCapsMask; // RULEUCC_* bits, e.g. Pause=0x20000
    std::uint32_t toggleCapsMask;  // RULEUTC_* bits, e.g. GenericToggle=0x40
    bool mReclaimable;
    bool mCapturable;
    std::uint8_t unknown_006A;
    std::uint8_t unknown_006B;
    std::uint32_t unknown_006C;
    std::uint32_t unknown_0004;

    static scfa::RType* sType;
    UnitAttributes() = default;

    /**
     * Seeds runtime attribute lanes from blueprint defaults, initializes the category universe from rules
     * empty-category lookup, and restores command/ toggle capability masks.
     */
    UnitAttributes(const RUnitBlueprint* blueprint, const RRuleGameRulesImpl* rules);

    /**
     * Returns the cached reflection descriptor for `UnitAttributes`.
     */
    [[nodiscard]] static scfa::RType* StaticGetClass();

    /**
     * Deserializes pointer/category/float/caps/bool lanes into one
     * `UnitAttributes` object.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Serializes pointer/category/float/caps/bool lanes from one
     * `UnitAttributes` object.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;
  };

  /**
   * Constructs/preregisters RTTI metadata for `UnitAttributes`.
   */
  [[nodiscard]] scfa::RType* preregister_UnitAttributesTypeInfo();
} // namespace moho
