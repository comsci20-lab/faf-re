// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "PlatformDefines.h"

#if SCFA_ARCH_X86 || SCFA_ARCH_X64
#include <immintrin.h>
#endif

namespace platform
{
  /**
   * Added in our engine implementation: the pause inside a spin-wait loop, which tells the core it is waiting so it
   * yields resources to the other hardware thread and saves power. x86.
   */
  inline void SpinPause() noexcept
  {
#if SCFA_ARCH_X86 || SCFA_ARCH_X64
    _mm_pause();
#elif SCFA_ARCH_ARM64
    __builtin_arm_isb(15);
#endif
  }
} // namespace platform
