// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "FpControl.h"
#include "PlatformDefines.h"

#include <float.h>

namespace platform
{
  /**
   * ARM64 has no x87 unit (legacy/math's x87 routines are software there, at the precision each asm routine sets
   * itself).
   */
  inline void SetX87PrecisionControl(
    const unsigned int precision
  ) noexcept
  {
#if SCFA_ARCH_X86
    (void)::_controlfp(precision, _MCW_PC);
#else
    (void)precision;
    LoadSimFloatingPointControl();
#endif
  }
} // namespace platform
