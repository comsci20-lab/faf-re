// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Startup thunk that constructs the CRandomStream type-info object.
   */
  void register_CRandomStreamTypeInfo();
} // namespace moho
