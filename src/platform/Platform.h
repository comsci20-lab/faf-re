// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#if defined(_MSC_VER)
#define FA_FASTCALL __fastcall
#define FORCE_EBO __declspec(empty_bases)
#define class_EBO class FORCE_EBO
#else
#define FA_FASTCALL
#endif

#include "PlatformDefines.h"

#if SCFA_PLATFORM_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <Windows.h>
#ifdef _MSC_VER
#pragma comment(lib, "Ws2_32.lib")
#endif
#else
#include <pthread.h>
#include <errno.h>
#include <time.h>
#endif

#if defined(_MSC_VER)
#include <intrin.h>
#define MOHO_FORCEINLINE __forceinline
#define MOHO_RESTRICT __restrict
#else
#if SCFA_ARCH_X86 || SCFA_ARCH_X64
#include <immintrin.h>
#endif
#define MOHO_FORCEINLINE inline __attribute__((always_inline))
#define MOHO_RESTRICT __restrict__
#endif

#if defined(_WINSOCKAPI_) && !defined(_WINSOCK2API_)
#error "winsock.h (v1) was included instead of winsock2.h. Fix your include order."
#endif

#ifdef CreateEvent
#undef CreateEvent
#undef SendMessage
#endif

#if defined(_MSC_VER)
#define MOHO_EMPTY_BASES __declspec(empty_bases)
#else
#define MOHO_EMPTY_BASES
#endif

