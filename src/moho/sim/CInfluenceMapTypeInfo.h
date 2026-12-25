// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/sim/CInfluenceMap.h"

namespace moho
{
  class CInfluenceMapTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters CInfluenceMap RTTI with the reflection system.
     */
    CInfluenceMapTypeInfo();

    /**
     * Scalar deleting destructor thunk for CInfluenceMapTypeInfo.
     */
    ~CInfluenceMapTypeInfo() override;

    /**
     * Returns the reflection type label for CInfluenceMap.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets CInfluenceMap size metadata and finalizes reflection type setup.
     */
    void Init() override;
  };

  /**
   * Owns reflected metadata for the `EThreatType` enum.
   */
  class EThreatTypeTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Preregisters `EThreatType` enum metadata with the reflection runtime.
     */
    EThreatTypeTypeInfo();

    /**
     * Scalar deleting-destructor thunk lane for `EThreatTypeTypeInfo`.
     */
    ~EThreatTypeTypeInfo() override;

    /**
     * Returns the reflected type label for `EThreatType`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes enum size metadata, registers enum entries, and finalizes.
     */
    void Init() override;

  private:
    /**
     * Registers the `THREATTYPE_` enum names and numeric values.
     */
    void AddEnums();
  };

  /**
   * Forces EThreatType type-info startup materialization.
   */
  void register_EThreatTypeTypeInfo();

} // namespace moho
