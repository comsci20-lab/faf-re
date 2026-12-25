// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class INetNATTraversalProviderTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters reflection metadata for
     * `INetNATTraversalProvider`.
     */
    INetNATTraversalProviderTypeInfo();

    /**
     * Scalar deleting destructor thunk for INetNATTraversalProviderTypeInfo.
     */
    ~INetNATTraversalProviderTypeInfo() override;

    /**
     * Returns the reflection type label for INetNATTraversalProvider.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets INetNATTraversalProvider object size metadata and finalizes type
     * initialization.
     */
    void Init() override;
  };

  /**
   * Ensures INetNATTraversalProvider type-info singleton construction and
   * registers process-exit teardown.
   */
  void register_INetNATTraversalProviderTypeInfo();
} // namespace moho
