// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/entity/Motor.h"

namespace scfa
{
  struct SerHelperBase;
} // namespace scfa

namespace moho
{
  class MotorTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters RTTI metadata for `moho::Motor`.
     */
    MotorTypeInfo();

    /**
     * Releases reflected base/field vectors for `moho::Motor` type info.
     */
    ~MotorTypeInfo() override;

    /**
     * Returns the reflection name literal for `moho::Motor`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected size metadata and finalizes the `moho::Motor` type.
     */
    void Init() override;
  };

  struct MotorSerializer : scfa::SerSaveLoadHelper<Motor>
  {};

  /**
   * Initializes global `MotorTypeInfo` storage and schedules exit cleanup.
   */
  void register_MotorTypeInfo();

  /**
   * Forces this translation unit's global `MotorSerializer` instance to link
   * into the reflection bootstrap sequence.
   */
  void register_MotorSerializer();
} // namespace moho
