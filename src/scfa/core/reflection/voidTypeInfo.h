// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include "scfa/core/reflection/Reflection.h"

class voidTypeInfo final : public scfa::RType
{
public:
  voidTypeInfo();
  ~voidTypeInfo() override;
  [[nodiscard]] const char* GetName() const override;
  void Init() override;
};

void register_voidTypeInfoStartup();
