// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CIntelTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs `CIntel` type-info storage and preregisters its RTTI mapping.
     */
    CIntelTypeInfo();

    /**
     * Scalar deleting destructor thunk for CIntelTypeInfo.
     */
    ~CIntelTypeInfo() override;

    /**
     * Returns the reflection type label for CIntel.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets CIntel size metadata, binds CIntel ref/delete callbacks, and
     * finalizes reflection registration for the type.
     */
    void Init() override;

  private:
    /**
     * Allocates a new CIntel object, default-constructs it, and returns a
     * typed reflection reference.
     */
    static scfa::RRef NewRef();

    /**
     * Default-constructs a CIntel object in provided storage and returns a
     * typed reflection reference.
     */
    static scfa::RRef CtrRef(void* objectPtr);

    /**
     * Destroys CIntel-owned intel handles and frees object storage.
     */
    static void Delete(void* objectPtr);

    /**
     * Destroys CIntel-owned intel handles without freeing object storage.
     */
    static void Destruct(void* objectPtr);
  };

  /**
   * Builds the startup `CIntelTypeInfo` object.
   */
  void register_CIntelTypeInfo();
} // namespace moho
