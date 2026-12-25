// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/collision/CColPrimitiveBase.h"
#include "moho/math/Sphere3.h"

namespace moho
{
  /**
   * Owns reflected metadata for `CColPrimitive<moho::math::Sphere3<float>>`.
   */
  class DColPrimSphereTypeInfo final : public scfa::RType
  {
  public:
    ~DColPrimSphereTypeInfo() override;

    /**
     * Returns the reflection type-name literal for `DColPrimSphere`.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Initializes reflection metadata for `CColPrimitive<moho::math::Sphere3<float>>`
     * (`sizeof = 0x20`) and adds the `CColPrimitiveBase` base lane.
     */
    void Init() override;

    /**
     * Registers `CColPrimitiveBase` as this type's reflected base at offset 0.
     */
    static void AddBase_CColPrimitiveBase(scfa::RType* typeInfo);
  };

  /**
   * Installs the startup-owned `DColPrimSphereTypeInfo` instance.
   */
  void register_DColPrimSphereTypeInfo();

  template <class T>
  [[nodiscard]] const T& Invalid();

  /**
   * Returns process-lifetime singleton invalid Sphere3f (center/radius set to NaN).
   */
  template <>
  [[nodiscard]] const moho::math::Sphere3f& Invalid<moho::math::Sphere3f>();
} // namespace moho
