// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  struct SNamedFootprint;

  /**
   * Owns reflected metadata for `SNamedFootprint`: `SFootprint` as its base at
   * offset 0, then `Name` and `Index`.
   */
  class SNamedFootprintTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters this descriptor for `typeid(SNamedFootprint)`; inlined into
     * `preregister_SNamedFootprintTypeInfo`.
     */
    SNamedFootprintTypeInfo();

    /**
     * Releases the reflected field and base vector storage.
     */
    ~SNamedFootprintTypeInfo() override;

    /**
     * Returns the reflected type label for `SNamedFootprint`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets the reflected size, installs the base and fields, and finalizes the
     * type.
     */
    void Init() override;

    /**
     * Registers `SFootprint` as this type's reflected base at offset 0, looking
     * its type up once into `SFootprint::sType`.
     */
    static void AddBase_SFootprint(scfa::RType* typeInfo);

  private:
    /**
     * The `SFootprint` base, then `Name` (`fa::string`) and
     * `Index` (`int`).
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  /**
   * Constructs the `SNamedFootprintTypeInfo` static, which preregisters it, and
   * returns it.
   */
  [[nodiscard]] scfa::RType* preregister_SNamedFootprintTypeInfo();

  /**
   * Preregisters `SNamedFootprint` RTTI.
   */
  void register_SNamedFootprintTypeInfoStartup();

  /**
   * Constructs the `scfa::RListType<SNamedFootprint>` static, which preregisters
   * it for `typeid(fa::list<SNamedFootprint>)`, and returns it.
   */
  [[nodiscard]] scfa::RType* preregister_SNamedFootprintListTypeInfo();

  /**
   * Preregisters `fa::list<SNamedFootprint>` RTTI.
   */
  void register_SNamedFootprintListTypeInfoStartup();
} // namespace moho
