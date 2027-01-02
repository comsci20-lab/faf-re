// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "PlatformDefines.h"

/**
 * The compiler's own calling conventions, for functions that only our code calls. `SCFA_PRESERVE_NONE`: the function
 * may use every register, so what it hands on stays in registers. `SCFA_PRESERVE_MOST`: it keeps nearly all registers
 * of its caller, for a rare call out of a fast path. They stand before the function's other attributes.
 *
 * On Windows for ARM64 they are the usual convention. For an exception the compiler there writes a mark on the stack,
 * and for these two it reserves no place for it: the mark lands on the return address, or on a register of the caller
 * (clang 23; LLVM's AArch64Subtarget::isCallingConvWin64 does not know them). A call of a function with a destructor is
 * enough, also one that was inlined at the link.
 */
#if SCFA_PLATFORM_WINDOWS && SCFA_ARCH_ARM64
#define SCFA_PRESERVE_NONE
#define SCFA_PRESERVE_MOST
#else
#define SCFA_PRESERVE_NONE [[clang::preserve_none]]
#define SCFA_PRESERVE_MOST [[clang::preserve_most]]
#endif
