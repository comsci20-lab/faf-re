// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation (issue #255): <objbase.h> for the Linux client. The client
// starts COM on the threads that use XACT and the texture codec; on Linux neither is COM
// (FAudio, DirectXTex's CPU code), so there is nothing to start or stop.

#if SCFA_PLATFORM_WINDOWS
#error "platform/posix/win32/objbase.h is for builds without the Windows SDK"
#endif

#include <Windows.h>

#define COINIT_MULTITHREADED 0x0u
#define COINIT_APARTMENTTHREADED 0x2u

inline HRESULT CoInitializeEx(
  void* const reserved,
  const DWORD flags
) noexcept
{
  (void)reserved;
  (void)flags;
  return S_OK;
}

inline HRESULT CoInitialize(
  void* const reserved
) noexcept
{
  return CoInitializeEx(reserved, COINIT_APARTMENTTHREADED);
}

inline void CoUninitialize() noexcept {}
