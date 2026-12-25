// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class SPropPriorityInfoTypeInfo : public scfa::RType
  {
  public:
    /**
     * Initializes and preregisters reflection metadata for `SPropPriorityInfo`.
     */
    SPropPriorityInfoTypeInfo();

    ~SPropPriorityInfoTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  class PropTypeInfo : public scfa::RType
  {
  public:
    /**
     * Initializes and preregisters reflection metadata for `Prop`.
     */
    PropTypeInfo();

    ~PropTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;

  private:
    /**
     * Adds `Entity` as the reflected base type at offset 0.
     */
    static void AddBase_Entity(scfa::RType* typeInfo);
  };

  /**
   * Constructs the `SPropPriorityInfoTypeInfo` static instance.
   */
  void register_SPropPriorityInfoTypeInfo();

  /**
   * Constructs the `PropTypeInfo` static instance.
   */
  void register_PropTypeInfo();
} // namespace moho
