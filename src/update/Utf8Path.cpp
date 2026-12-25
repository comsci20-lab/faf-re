// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "update/Utf8Path.h"

#include <cstdlib>

#include "platform/PlatformDefines.h"
#if SCFA_PLATFORM_WINDOWS
#include <Windows.h>
#endif

std::filesystem::path moho::PathFromUtf8(
  const std::string_view text
)
{
#if SCFA_PLATFORM_POSIX
  return std::filesystem::path(text);
#else
  const int bytes = static_cast<int>(text.size());
  std::wstring wide(static_cast<std::size_t>(::MultiByteToWideChar(CP_UTF8, 0, text.data(), bytes, nullptr, 0)), L'\0');
  ::MultiByteToWideChar(CP_UTF8, 0, text.data(), bytes, wide.data(), static_cast<int>(wide.size()));
  return wide;
#endif
}

std::string moho::PathToUtf8(
  const std::filesystem::path& path
)
{
#if SCFA_PLATFORM_POSIX
  return path.string();
#else
  const std::wstring& wide = path.native();
  const int letters = static_cast<int>(wide.size());
  const int bytes = ::WideCharToMultiByte(CP_UTF8, 0, wide.data(), letters, nullptr, 0, nullptr, nullptr);
  std::string text(static_cast<std::size_t>(bytes), '\0');
  ::WideCharToMultiByte(CP_UTF8, 0, wide.data(), letters, text.data(), bytes, nullptr, nullptr);
  return text;
#endif
}

std::filesystem::path moho::PathFromEnv(
  const char* const name
)
{
#if SCFA_PLATFORM_POSIX
  const char* const value = std::getenv(name);
  return value != nullptr ? std::filesystem::path(value) : std::filesystem::path();
#else
  const wchar_t* const value = ::_wgetenv(PathFromUtf8(name).c_str());
  return value != nullptr ? std::filesystem::path(value) : std::filesystem::path();
#endif
}
