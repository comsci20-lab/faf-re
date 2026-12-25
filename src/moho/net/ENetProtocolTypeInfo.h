// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Owns reflected enum descriptor for `ENetProtocolType`.
   */
  class ENetProtocolTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Constructs and preregisters the `ENetProtocolType` enum descriptor.
     */
    ENetProtocolTypeInfo();

    /**
     * Scalar deleting-destructor lane for enum type descriptor.
     */
    ~ENetProtocolTypeInfo() override;

    /**
     * Returns reflected enum type label.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes enum width, installs enum labels, and finalizes type metadata.
     */
    void Init() override;

  private:
    /**
     * Adds `NETPROTO_`-prefixed enum labels (`None`, `TCP`, `UDP`).
     */
    void AddEnums();
  };

  /**
   * Ensures `ENetProtocolTypeInfo` is constructed and registers teardown at
   * process exit.
   */
  void register_ENetProtocolTypeInfo();
} // namespace moho
