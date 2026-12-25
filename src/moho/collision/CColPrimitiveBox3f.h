// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/collision/CColPrimitiveBase.h"
#include "moho/math/Box3.h"

namespace moho
{
  /**
   * Touches startup-owned Box3f typeinfo storage so process-lifetime static
   * teardown is retained by CRT registration.
   */
  void register_Box3fTypeInfo();

  /**
   * Owns reflected metadata for `CColPrimitive<moho::math::Box3<float>>`.
   */
  class DColPrimBoxTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs the typeinfo object and pre-registers the
     * `CColPrimitive<moho::math::Box3f>` RTTI lane.
     */
    DColPrimBoxTypeInfo();

    ~DColPrimBoxTypeInfo() override;

    /**
     * Returns the reflection type-name literal for `DColPrimBox`.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Initializes reflection metadata for `CColPrimitive<moho::math::Box3<float>>`
     * (`sizeof = 0x4C`) and adds the `CColPrimitiveBase` base lane.
     */
    void Init() override;

    /**
     * Registers `CColPrimitiveBase` as this type's reflected base at offset 0.
     */
    static void AddBase_CColPrimitiveBase(scfa::RType* typeInfo);
  };

  /**
   * Installs the startup-owned `DColPrimBoxTypeInfo` instance.
   */
  void register_DColPrimBoxTypeInfo();

  class Box3fTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters reflection metadata for `moho::math::Box3<float>`.
     */
    Box3fTypeInfo();

    ~Box3fTypeInfo() override;

    /**
     * Returns the reflection type-name literal for Box3f.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected object size and finalizes RType initialization.
     */
    void Init() override;
  };

  template <class T>
  [[nodiscard]] const T& Invalid();

  /**
   * Returns process-lifetime singleton invalid Box3f (all coordinates/extents set to NaN).
   */
  template <>
  [[nodiscard]] const moho::math::Box3f& Invalid<moho::math::Box3f>();
} // namespace moho
