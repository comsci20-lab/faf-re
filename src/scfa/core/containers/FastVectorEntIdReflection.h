// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/containers/FastVector.h"
#include "scfa/core/reflection/Reflection.h"
#include "moho/unit/core/IUnit.h"

namespace scfa
{
  template <class T>
  class RFastVectorType;

  /**
   * Reflection/indexing adapter for `scfa::fastvector<moho::EntId>`.
   *
   * Every element access this adapter performs, though, treats storage as a
   * flat array of 4-byte words -- the exact layout
   * `RFastVectorType<unsigned int>` uses. That is why the linker folds this
   * class's `SetCount` and `SerLoad` resize call into the very same compiled
   * body as `scfa::FastVectorUIntResize`.
   */
  template <>
  class RFastVectorType<moho::EntId> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `scfa::fastvector<moho::EntId>`.
     */
    RFastVectorType();

    ~RFastVectorType() override;

    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;

    void SetCount(void* obj, int count) const override;
  };

  /**
   * Constructs the `fastvector<moho::EntId>` reflection descriptor.
   */
  void register_RFastVectorType_EntId();
} // namespace scfa
