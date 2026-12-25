// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Constructs/preregisters RTTI metadata for `SSTIArmyConstantData`.
   */
  [[nodiscard]] scfa::RType* preregister_SSTIArmyConstantDataTypeInfo();
} // namespace moho
