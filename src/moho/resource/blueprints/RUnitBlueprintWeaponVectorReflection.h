// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  struct RUnitBlueprintWeapon;
}

namespace scfa
{
  class RVectorType_RUnitBlueprintWeapon final : public RType, public RIndexed
  {
  public:
    ~RVectorType_RUnitBlueprintWeapon() override;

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
  [[nodiscard]] scfa::RType* preregister_VectorRUnitBlueprintWeaponType();

  /**
   * Startup lane that preregisters `vector<RUnitBlueprintWeapon>` reflection
   * metadata and installs teardown callback.
   */
  void register_VectorRUnitBlueprintWeaponType();
} // namespace moho
