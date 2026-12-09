// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

// Force-included into every Windows engine translation unit (src/CMakeLists.txt)
// and into the Linux and macOS builds (cmake/ScfaPosix.cmake).
//
// The recovered tree pins the Win32 layout of the 2007 binary with thousands of
// `SCFA_LAYOUT_ASSERT(sizeof(T) == 0xNN)` / `SCFA_LAYOUT_ASSERT(offsetof(T, m) == 0xNN)`.
// Those numbers are facts about the x86 image with its exact container layout:
// on x64 every pointer, vtable pointer and size_t is 8 bytes, and the game's x86
// build drops the containers' unused words (legacy/containers/Layout.h), so
// every assert on a type that holds a pointer or a container fails there. Only
// the x86 build with SCFA_RETAIL_LAYOUT on (preset clang-x86-retail-layout) keeps
// all of them; elsewhere `SCFA_LAYOUT_ASSERT` compiles to a no-op `static_assert(true)`
// while standard `static_assert` stays active on every build for portable invariants
// (wire formats, file headers, shader buffers, template constraints).
#include "PlatformDefines.h"

#if defined(__cplusplus)
#if SCFA_ARCH_X86 && (!defined(SCFA_RETAIL_LAYOUT) || SCFA_RETAIL_LAYOUT != 0)
#define SCFA_LAYOUT_ASSERT(...) static_assert(__VA_ARGS__)
#else
#define SCFA_LAYOUT_ASSERT(...) static_assert(true, "x86 layout assert, not checked in this build")
#endif
#endif
