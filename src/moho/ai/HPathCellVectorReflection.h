// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/Vector.h"
#include "moho/ai/CAiPathFinder.h"

namespace scfa
{
  template <class T>
  class RVectorType;

  /**
   * Reflection/indexing adapter for `fa::vector<moho::HPathCell>` — the
   * value-element sibling of `RVectorType<moho::SimArmy*>`. `HPathCell` is a
   * 4-byte packed path-grid cell, so the element (de)serialize lanes read/write
   * cell *values* through `moho::HPathCell::sType`.
   */
  template <>
  class RVectorType<moho::HPathCell> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;

    void SetCount(void* obj, int count) const override;
  };
} // namespace scfa

namespace moho
{
  /**
   * Constructs/preregisters the startup-owned reflection descriptor for
   * `std::vector<moho::HPathCell>` under `typeid(std::vector<HPathCell>)`.
   */
  [[nodiscard]] scfa::RType* register_HPathCellVectorType_00();

  /**
   * Registers `vector<HPathCell>` reflection.
   */
  void register_HPathCellVectorType();
} // namespace moho
