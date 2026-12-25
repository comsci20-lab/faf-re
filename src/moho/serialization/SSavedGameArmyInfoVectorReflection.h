// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/Vector.h"
#include "moho/serialization/SSavedGameArmyInfo.h"

namespace scfa
{
  /**
   * Reflection/indexing adapter for `fa::vector<moho::SSavedGameArmyInfo>`.
   */
  class RVectorType_SSavedGameArmyInfo final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RVectorType_SSavedGameArmyInfo() override;

    const char* GetName() const override;

    fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;

    void SetCount(void* obj, int count) const override;
  };

  RRef* RRef_SSavedGameArmyInfo(RRef* outRef, moho::SSavedGameArmyInfo* value);

  /**
   * Constructs/preregisters RTTI metadata for
   * `fa::vector<moho::SSavedGameArmyInfo>`.
   */
  [[nodiscard]] RType* preregister_SSavedGameArmyInfoVectorTypeStartup();

  /**
   * Lazily ensures preregistration and returns RTTI for
   * `fa::vector<moho::SSavedGameArmyInfo>`.
   */
  [[nodiscard]] RType* ResolveSavedGameArmyInfoVectorType();
} // namespace scfa
