// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/entity/EntityCategorySetTypeInfo.h"

namespace moho
{
  class EntityCategoryTypeInfo final : public BVSetRType<const RBlueprint*, EntityCategoryHelper>
  {
  public:
    EntityCategoryTypeInfo();

    ~EntityCategoryTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

    static scfa::RRef NewRef();

    static scfa::RRef CpyRef(scfa::RRef* sourceRef);

    static void Delete(void* objectStorage);

    static scfa::RRef CtrRef(void* objectStorage);

    static scfa::RRef MovRef(void* objectStorage, scfa::RRef* sourceRef);

    static void Destruct(void* objectStorage);
  };

  void register_EntityCategoryTypeInfoStartup();
} // namespace moho
