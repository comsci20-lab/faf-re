// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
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
