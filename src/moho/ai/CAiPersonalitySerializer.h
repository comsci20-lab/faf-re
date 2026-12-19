// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Preregisters startup RTTI for the legacy AI `SValuePair` lane and installs
   * process-exit cleanup.
   */
  void register_SValuePairTypeInfo();
} // namespace moho
