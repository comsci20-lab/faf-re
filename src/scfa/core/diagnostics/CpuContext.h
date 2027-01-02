// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

namespace scfa::diag
{
  /**
   * The registers of a thread's CONTEXT that a walk over its stack starts from, and the processor that the walk names.
   * Each processor has its own names for them. Added in our engine implementation.
   */
#if SCFA_ARCH_X86
  inline constexpr DWORD kCpuOfContext = IMAGE_FILE_MACHINE_I386;
  inline constexpr auto kProgramCounter = &CONTEXT::Eip;
  inline constexpr auto kStackPointer = &CONTEXT::Esp;
  inline constexpr auto kFramePointer = &CONTEXT::Ebp;
#elif SCFA_ARCH_X64
  inline constexpr DWORD kCpuOfContext = IMAGE_FILE_MACHINE_AMD64;
  inline constexpr auto kProgramCounter = &CONTEXT::Rip;
  inline constexpr auto kStackPointer = &CONTEXT::Rsp;
  inline constexpr auto kFramePointer = &CONTEXT::Rbp;
#elif SCFA_ARCH_ARM64
  inline constexpr DWORD kCpuOfContext = IMAGE_FILE_MACHINE_ARM64;
  inline constexpr auto kProgramCounter = &CONTEXT::Pc;
  inline constexpr auto kStackPointer = &CONTEXT::Sp;
#endif

  [[nodiscard]] inline ULONG_PTR ProgramCounter(
    const CONTEXT& context
  ) noexcept
  {
    return static_cast<ULONG_PTR>(context.*kProgramCounter);
  }

  [[nodiscard]] inline ULONG_PTR StackPointer(
    const CONTEXT& context
  ) noexcept
  {
    return static_cast<ULONG_PTR>(context.*kStackPointer);
  }

  [[nodiscard]] inline ULONG_PTR FramePointer(
    const CONTEXT& context
  ) noexcept
  {
#if SCFA_ARCH_ARM64
    return static_cast<ULONG_PTR>(context.Fp); // in a union without a name, to which no member pointer goes
#else
    return static_cast<ULONG_PTR>(context.*kFramePointer);
#endif
  }
} // namespace scfa::diag
