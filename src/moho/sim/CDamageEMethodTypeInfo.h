// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "moho/sim/CDamage.h"

namespace moho
{
  /**
   * Owns reflected metadata for `CDamageMethod`.
   */
  class CDamageEMethodTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Releases one `CDamageMethod` enum descriptor instance.
     */
    ~CDamageEMethodTypeInfo() override;

    /**
     * Returns the reflected enum type label `"CDamage::EMethod"`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets enum width, runs base reflection initialization, registers enum
     * names/values, and finishes type setup.
     */
    void Init() override;

  private:
    /**
     * Registers the `CDamage::` method enum lexical/value mapping.
     */
    static void AddEnums(scfa::REnumType* typeInfo);
  };

  /**
   * Constructs/preregisters the process-global `CDamageEMethodTypeInfo`
   * descriptor for `typeid(CDamageMethod)`.
   */
  [[nodiscard]] scfa::REnumType* preregister_CDamageEMethodTypeInfo();

  /**
   * Runs preregistration for `CDamageEMethodTypeInfo`.
   */
  void register_CDamageEMethodTypeInfo();
} // namespace moho
