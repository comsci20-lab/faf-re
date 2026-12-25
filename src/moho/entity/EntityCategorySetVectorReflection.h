// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/Vector.h"
#include "moho/entity/EntityCategorySetTypeInfo.h"

namespace scfa
{
  template <class T>
  class RVectorType;

  /**
   * Reflection/indexing adapter for `fa::vector<moho::EntityCategorySet>`.
   */
  template <>
  class RVectorType<moho::EntityCategorySet> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RVectorType() override;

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
   * Constructs and preregisters RTTI for `vector<EntityCategorySet>`.
   */
  [[nodiscard]] scfa::RType* register_EntityCategorySetVectorType();

  /**
   * Registers `vector<EntityCategorySet>` reflection.
   */
  void register_EntityCategorySetVectorTypeStartup();

  /**
   * Per-T canonical-template-helper binding for the engine-instantiated
   * `fa::vector<EntityCategorySet>::push_back(const&)` fast/slow-path body (40-byte element stride).
   */
  void PushBackEntityCategorySetVector(fa::vector<EntityCategorySet>& destination, const EntityCategorySet& value);
} // namespace moho
