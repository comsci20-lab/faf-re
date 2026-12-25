// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Owns reflection metadata for `RPropBlueprint`.
   */
  class RPropBlueprintTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RPropBlueprint`.
     */
    RPropBlueprintTypeInfo();

    /**
     * Releases base/field reflection vectors and tears down this typeinfo.
     */
    ~RPropBlueprintTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RPropBlueprint` size, registers `REntityBlueprint` base metadata,
     * and publishes `Display`/`Defense`/`Economy` section fields.
     */
    void Init() override;

  private:
    /**
     * Adds `REntityBlueprint` as the reflected base class lane.
     */
    static void AddBaseREntityBlueprint(scfa::RType* typeInfo);
  };

  /**
   * Materializes and startup-registers `RPropBlueprintTypeInfo`.
   */
  void register_RPropBlueprintTypeInfo();
} // namespace moho
