// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

/**
 * How the file name of each program of ours ends (src/CMakeLists.txt, SCFA_PROGRAM_SUFFIX). Added in our engine
 * implementation.
 */
#if !SCFA_PLATFORM_WINDOWS
#define SCFA_PROGRAM_ENDING ""
#elif SCFA_ARCH_ARM64
#define SCFA_PROGRAM_ENDING "_arm64.exe"
#elif SCFA_ARCH_64BIT
#define SCFA_PROGRAM_ENDING "_x64.exe"
#else
#define SCFA_PROGRAM_ENDING ".exe"
#endif
