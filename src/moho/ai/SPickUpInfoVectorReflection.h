// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  struct SPickUpInfo;
}

namespace scfa
{
  /**
   * Reflected descriptor for the intrusive-weak vector `vector<SPickUpInfo>`
   * (elements: a `WeakPtr<Unit>` and a float). Its complete-object layout is
   * the same as `RVectorType_ResourceDeposit`'s (bases `RType`/`RObject` (via
   * RType)/`RIndexed`), but it is a distinct class with its own primary and
   * RIndexed vtables and RTTI.
   */
  class RVectorType_SPickUpInfo final : public RType, public RIndexed
  {
  public:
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
   * Constructs/preregisters RTTI metadata for the intrusive-weak
   * `vector<moho::SPickUpInfo>` reflected descriptor.
   */
  [[nodiscard]] scfa::RType* preregister_VectorSPickUpInfoType();

  /**
   * Runs the vector<SPickUpInfo> preregistration at process static-init and
   * registers the descriptor teardown with `atexit`.
   */
  void register_VectorSPickUpInfoType();
} // namespace moho
