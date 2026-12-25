// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  struct REntityBlueprint;

  class REntityBlueprintTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `REntityBlueprint`.
     */
    REntityBlueprintTypeInfo();

    ~REntityBlueprintTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `REntityBlueprint` size, registers `RBlueprint` base metadata,
     * and publishes entity-blueprint field descriptors.
     */
    void Init() override;

  private:
    /**
     * Adds `RBlueprint` as the reflected base class lane.
     */
    static void AddBaseRBlueprint(scfa::RType* typeInfo);

    /**
     * Registers `REntityBlueprint` field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  /**
   * Materializes and startup-registers `REntityBlueprintTypeInfo`.
   */
  void register_REntityBlueprintTypeInfo();

  /**
   * Materializes and startup-registers the reflected `EFootprintFlags` enum
   * descriptor.
   */
  void register_EFootprintFlagsTypeInfo();

  /**
   * Materializes and startup-registers the reflected `vector<string>`
   * descriptor.
   */
  void register_RStringVectorTypeInfo();
} // namespace moho

namespace scfa
{

} // namespace scfa
