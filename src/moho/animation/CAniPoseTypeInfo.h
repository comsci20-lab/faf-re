// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAniPoseTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `CAniPose` RTTI for this type-info helper.
     */
    CAniPoseTypeInfo();

    ~CAniPoseTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets size = 0x90, then finalizes.
     */
    void Init() override;

    /**
     * Allocates one default-initialized `CAniPose` and returns its typed
     * reflection reference.
     */
    static scfa::RRef NewRef();

    /**
     * Allocates one destination `CAniPose`, copy-constructs it from the source
     * reference, and returns the typed reflection reference.
     */
    static scfa::RRef CpyRef(scfa::RRef* sourceRef);

    /**
     * Destroys and frees one heap-owned `CAniPose`.
     */
    static void Delete(void* objectStorage);

    /**
     * Placement-initializes one `CAniPose` in caller-provided storage and
     * returns its typed reflection reference.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Placement-copy-constructs one `CAniPose` in caller-provided storage from
     * the source reflection reference.
     */
    static scfa::RRef MovRef(void* objectStorage, scfa::RRef* sourceRef);

    /**
     * Runs the `CAniPose` destructor in place without freeing storage.
     */
    static void Destruct(void* objectStorage);
  };

  /**
   * Ensures startup construction of `CAniPoseTypeInfo`.
   */
  void register_CAniPoseTypeInfoStartup();
} // namespace moho
