// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Strategic-icon lane classification used by world-session icon rendering.
   */
  enum EGenericIconType : std::int32_t
  {
    GIT_Land = 0,
    GIT_LandHL = 1,
    GIT_Naval = 2,
    GIT_NavalHL = 3,
    GIT_Air = 4,
    GIT_AirHL = 5,
    GIT_Structure = 6,
    GIT_StructureHL = 7,
  };

  /**
   * Owns reflected metadata for the `EGenericIconType` enum.
   */
  class EGenericIconTypeTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Preregisters the enum type descriptor for `EGenericIconType` with the reflection registry.
     */
    EGenericIconTypeTypeInfo();

    /**
     * Scalar deleting-destructor lane for the enum type descriptor.
     */
    ~EGenericIconTypeTypeInfo() override;

    /**
     * Returns the reflected enum type label.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes enum width, installs enum labels, then finalizes metadata.
     */
    void Init() override;

  private:
    /**
     * Registers the `GIT_` icon-type enum names and integer values.
     */
    void AddEnums();
  };

  /**
   * Constructs the static `EGenericIconTypeTypeInfo` descriptor in place and returns it; construction preregisters
   * `EGenericIconType` with the reflection registry.
   */
  [[nodiscard]] scfa::REnumType* preregister_EGenericIconTypeTypeInfo();
} // namespace moho
