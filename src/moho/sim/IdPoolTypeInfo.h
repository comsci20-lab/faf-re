// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class IdPoolTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for `IdPool`.
     */
    IdPoolTypeInfo();

    ~IdPoolTypeInfo() override;

    /**
     * Returns the reflection type-name literal for `IdPool`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected `IdPool` size metadata and binds lifecycle callbacks.
     */
    void Init() override;

  private:
    static scfa::RRef NewRef();

    static scfa::RRef CtrRef(void* objectStorage);

    static void Delete(void* objectStorage);

    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs the startup `IdPoolTypeInfo` object, which preregisters it.
   */
  void register_IdPoolTypeInfo();
} // namespace moho
