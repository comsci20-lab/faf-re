// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class SSessionSaveDataTypeInfo final : public scfa::RType
  {
  public:
    SSessionSaveDataTypeInfo();

    ~SSessionSaveDataTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

    static scfa::RRef NewRef();

    static scfa::RRef CtrRef(void* objectStorage);

    static void Delete(void* objectStorage);

    static void Destruct(void* objectStorage);
  };

  void register_SSessionSaveDataTypeInfoStartup();
} // namespace moho
