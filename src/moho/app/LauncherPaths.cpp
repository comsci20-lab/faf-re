// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include "moho/app/LauncherPaths.h"

#include <algorithm>
#include <cstdlib>
#include <system_error>

#include "platform/PlatformDefines.h"
#if SCFA_PLATFORM_POSIX
#include "platform/posix/NativePath.h"
#else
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

std::filesystem::path moho::NativeFolder(
  const std::string& engineFolder
)
{
  std::string folder = engineFolder;
  while (folder.size() > 1 && (folder.back() == '/' || folder.back() == '\\')) {
    folder.pop_back();
  }
#if SCFA_PLATFORM_POSIX
  return platform::posix::NativePath(folder.c_str());
#else
  return PathFromUtf8(folder);
#endif
}

std::vector<std::filesystem::path> moho::FafDataFolders(
  const std::vector<std::filesystem::path>& initFiles
)
{
  std::vector<std::filesystem::path> folders;
  std::vector<std::filesystem::path> seen;
  const auto add = [&](const std::filesystem::path& folder) {
    std::error_code error;
    const std::filesystem::path canonical = std::filesystem::weakly_canonical(folder, error);
    const std::filesystem::path& key = error ? folder : canonical;
    if (std::ranges::find(seen, key) == seen.end()) {
      seen.push_back(key);
      folders.push_back(folder);
    }
  };
  std::error_code error;
  for (const std::filesystem::path& initFile : initFiles) {
    if (initFile.empty()) {
      continue;
    }
    const std::filesystem::path data = std::filesystem::absolute(initFile, error).parent_path().parent_path();
    add(data);
#if SCFA_PLATFORM_POSIX
    // Only the link scfa-launch made: FAF's own gamedata may be a link to somewhere else in turn.
    if (const std::filesystem::path link = std::filesystem::read_symlink(data / "gamedata", error); !error) {
      add((data / link).lexically_normal().parent_path());
    }
#endif
  }
#if SCFA_PLATFORM_POSIX
  if (const std::filesystem::path home = PathFromEnv("HOME"); home.is_absolute()) {
    add(home / ".faforever");
  }
#else
  if (const std::filesystem::path programData = PathFromEnv("ProgramData"); !programData.empty()) {
    add(programData / "FAForever");
  }
#endif
  return folders;
}
