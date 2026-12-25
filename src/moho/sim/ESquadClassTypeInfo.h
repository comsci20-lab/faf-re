// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "moho/sim/ESquadClass.h"

namespace moho
{
  /**
   * Owns reflected metadata for the `ESquadClass` enum.
   */
  class ESquadClassTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Scalar deleting-destructor lane for the enum descriptor.
     */
    ~ESquadClassTypeInfo() override;

    /**
     * Returns the reflected enum label.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes enum-size metadata, installs enum values, then finalizes the type.
     */
    void Init() override;

  private:
    /**
     * Registers `SQUADCLASS_` lexical tokens and mapped integer values.
     */
    void AddEnums();
  };
} // namespace moho
