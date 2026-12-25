// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class LAiAttackerImpl;

  class LAiAttackerImplTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `LAiAttackerImpl` RTTI into the reflection lookup table.
     */
    LAiAttackerImplTypeInfo();

    ~LAiAttackerImplTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

    static void __stdcall AddBase_CTask(scfa::RType* typeInfo);

    /**
     * Allocates one `LAiAttackerImpl` and returns a reflection reference to
     * the constructed object.
     */
    static scfa::RRef NewRef();

    /**
     * Constructs one `LAiAttackerImpl` in caller-provided storage and returns
     * a reflection reference to it.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    static void Delete(void* objectStorage);

    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs the `LAiAttackerImpl` type-info helper and installs process-exit
   * cleanup.
   */
  void register_LAiAttackerImplTypeInfo();
} // namespace moho
