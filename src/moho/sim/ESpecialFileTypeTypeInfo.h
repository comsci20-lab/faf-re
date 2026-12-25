// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "moho/sim/SpecialFileType.h"

namespace moho
{
  /**
   * Owns reflected metadata for `ESpecialFileType`.
   */
  class ESpecialFileTypeTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Releases one `ESpecialFileType` enum descriptor instance.
     */
    ~ESpecialFileTypeTypeInfo() override;

    /**
     * Returns the reflected enum type label `"ESpecialFileType"`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets enum width, runs base reflection initialization, registers enum
     * names/values, and finishes type setup.
     */
    void Init() override;

  private:
    /**
     * Registers the `SFT_` enum lexical/value mapping.
     */
    static void AddEnums(scfa::REnumType* typeInfo);
  };

  /**
   * Constructs/preregisters the process-global `ESpecialFileTypeTypeInfo`
   * descriptor for `typeid(ESpecialFileType)`.
   */
  [[nodiscard]] scfa::REnumType* preregister_ESpecialFileTypeTypeInfo();

  /**
   * Runs preregistration for `ESpecialFileTypeTypeInfo`.
   */
  void register_ESpecialFileTypeTypeInfo();
} // namespace moho
