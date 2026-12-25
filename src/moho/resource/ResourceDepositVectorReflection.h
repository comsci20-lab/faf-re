// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  struct ResourceDeposit;
}

namespace scfa
{
  class RVectorType_ResourceDeposit final : public RType, public RIndexed
  {
  public:
    ~RVectorType_ResourceDeposit() override;

    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const RRef& ref) const override;

    [[nodiscard]] const RIndexed* IsIndexed() const override;

    void Init() override;

    static void SerLoad(ReadArchive* archive, void* objectPtr, int version, RRef* ownerRef);

    static void SerSave(WriteArchive* archive, void* objectPtr, int version, RRef* ownerRef);

    [[nodiscard]] RRef SubscriptIndex(void* obj, int ind) const override;

    [[nodiscard]] size_t GetCount(void* obj) const override;

    void SetCount(void* obj, int count) const override;
  };
} // namespace scfa

namespace moho
{
  /**
   * Constructs/preregisters RTTI metadata for
   * `fa::vector<moho::ResourceDeposit>`.
   */
  [[nodiscard]] scfa::RType* preregister_VectorResourceDepositType();
  void register_VectorResourceDepositType();
} // namespace moho
