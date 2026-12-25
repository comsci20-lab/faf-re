// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Used by SSTITarget command targeting (entity vs position vs none).
   */
  enum class ESTITargetType : std::int32_t
  {
    None = 0,
    Entity = 1,
    Position = 2,
  };

  /**
   * Reflection type-info for the `ESTITargetType` enum. Registers itself in
   * the scfa pre-RType map under `typeid(ESTITargetType)` and exposes named
   * enum values via `AddEnums`.
   */
  class ESTITargetTypeTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Calls `scfa::REnumType::REnumType()`, registers `this` under
     * `typeid(ESTITargetType)`, and installs the type-info vtable.
     */
    ESTITargetTypeTypeInfo();

    ~ESTITargetTypeTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `mSize = sizeof(ESTITargetType)`, registers all enum values via
     * `AddEnums`, then finalizes.
     */
    void Init() override;

  private:
    /**
     * Sets prefix `STITARGET_` and registers `None`, `Entity`, and
     * `Position` enum values.
     */
    static void AddEnums(scfa::REnumType* enumType);
  };

  void register_ESTITargetTypeTypeInfoStartup();
} // namespace moho
