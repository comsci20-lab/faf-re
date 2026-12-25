// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAiReconDBImplTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters `CAiReconDBImpl` RTTI into the reflection lookup table.
     */
    CAiReconDBImplTypeInfo();

    /**
     * Destroys the type-info object and conditionally frees the allocation
     * through the scalar-delete thunk path.
     */
    ~CAiReconDBImplTypeInfo() override;

    /**
     * Returns the reflection name string for `CAiReconDBImpl`.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Registers `CAiReconDBImpl` reflection metadata (size, alloc/ctor/dtor
     * callbacks, base type chain).
     */
    void Init() override;

  private:
    /**
     * Binds the reflection allocation/construction/destruction callback lanes
     * for `CAiReconDBImpl`.
     */
    void BindFactoryCallbacks() noexcept;
  };

  /**
   * Constructs the `CAiReconDBImplTypeInfo` helper and installs process-exit
   * cleanup.
   */
  void register_CAiReconDBImplTypeInfo();

  /**
   * Constructs/preregisters reflection metadata for
   * `fa::vector<ReconBlip*>`.
   */
  [[nodiscard]] scfa::RType* preregister_RVectorType_ReconBlipPtr();

  /**
   * Registers `vector<ReconBlip*>` reflection metadata.
   */
  void register_RVectorType_ReconBlipPtr();

  /**
   * Constructs/preregisters reflection metadata for recon-blip map storage.
   */
  [[nodiscard]] scfa::RType* preregister_RMultiMapType_SReconKey_ReconBlipPtr();

  /**
   * Registers recon-blip map reflection metadata.
   */
  void register_RMultiMapType_SReconKey_ReconBlipPtr();
} // namespace moho
