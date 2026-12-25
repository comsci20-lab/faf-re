// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAimManipulatorTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Initializes RTTI base lanes and preregisters `CAimManipulator` type metadata.
     */
    CAimManipulatorTypeInfo();

    ~CAimManipulatorTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Initializes reflection metadata for `CAimManipulator` (`sizeof = 0x110`)
     * and installs known callback lanes.
     */
    void Init() override;

  private:
    /**
     * Creates a reflected owned-reference lane for `CAimManipulator`.
     */
    static scfa::RRef NewRef();

    /**
     * Creates a reflected in-place reference lane for `CAimManipulator`.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Deleting-dtor callback lane for reflected `CAimManipulator` storage.
     */
    static void Delete(void* objectStorage);

    /**
     * Non-deleting destructor callback lane for reflected `CAimManipulator` storage.
     */
    static void Destruct(void* objectStorage);

    /**
     * Registers `IAniManipulator` as reflection base for `CAimManipulator`.
     */
    static void AddBase_IAniManipulator(scfa::RType* typeInfo);
  };

  /**
   * Registers `CAimManipulator` RTTI startup owner and installs process-exit
   * cleanup for its static storage.
   */
  void register_CAimManipulatorTypeInfo();
} // namespace moho
