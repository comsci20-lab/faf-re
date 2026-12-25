// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "../../PlatformDefines.h"

// Added in our engine implementation (dedicated-server plan WPL.5): the MSVC CRT
// <direct.h> calls the shared code uses, for the Linux build. There are no drives: every
// drive's working directory is the process's, and the current drive is reported as none
// (0).

#if SCFA_PLATFORM_WINDOWS
#error "platform/posix/win32/direct.h is for builds without the Windows SDK"
#endif

#include <cstddef>

#include <sys/stat.h>
#include <unistd.h>

inline char* _getcwd(
  char* const buffer,
  const int length
) noexcept
{
  return ::getcwd(buffer, static_cast<std::size_t>(length));
}

inline char* _getdcwd(
  int,
  char* const buffer,
  const int length
) noexcept
{
  return ::getcwd(buffer, static_cast<std::size_t>(length));
}

inline int _getdrive() noexcept
{
  return 0;
}

inline int _mkdir(
  const char* const path
) noexcept
{
  char unixPath[4096];
  std::size_t at = 0;
  for (; path[at] != '\0' && at + 1 < sizeof(unixPath); ++at) {
    unixPath[at] = path[at] == '\\' ? '/' : path[at];
  }
  unixPath[at] = '\0';
  return ::mkdir(unixPath, 0755);
}
