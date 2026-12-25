// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace scfa
{
  class SerConstructResult;
  class SerSaveConstructArgsResult;
} // namespace scfa

namespace moho
{
  class CUnitCommandQueueTypeInfo : public scfa::RType
  {
  public:
    CUnitCommandQueueTypeInfo();

    ~CUnitCommandQueueTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    static void AddBase_Broadcaster_EUnitCommandQueueStatus(scfa::RType* typeInfo);
  };

  void register_CUnitCommandQueueTypeInfo();
} // namespace moho
