// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CSimResourcesTypeInfo : public scfa::RType
  {
  public:
    /**
     * Initializes the base reflection type state and preregisters RTTI
     * ownership for `CSimResources`.
     */
    CSimResourcesTypeInfo();

    ~CSimResourcesTypeInfo() override;

    /**
     * Returns reflection type-name literal for `CSimResources`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `CSimResources` reflection size metadata and binds typed
     * new/construct/delete/destruct callbacks before finalization.
     */
    void Init() override;

  private:
    /**
     * Registers `ISimResources` as reflection base metadata at offset `0`.
     */
    static void AddBase_ISimResources(scfa::RType* typeInfo);

    /**
     * Allocates + default-constructs one `CSimResources` and returns its typed
     * reflection reference.
     */
    static scfa::RRef NewRef();

    /**
     * Default-constructs one `CSimResources` in caller-provided storage and
     * returns its typed reflection reference.
     */
    static scfa::RRef CtrRef(void* objectPtr);

    /**
     * Deletes one `CSimResources` object through its virtual deleting
     * destructor.
     */
    static void Delete(void* objectPtr);

    /**
     * Runs `CSimResources` non-deleting destructor on in-place storage.
     */
    static void Destruct(void* objectPtr);
  };

  /**
   * Constructs startup-owned `CSimResourcesTypeInfo` storage and registers
   * process-exit teardown.
   */
  void register_CSimResourcesTypeInfo();
} // namespace moho
