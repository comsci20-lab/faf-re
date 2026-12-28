// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/app/FetchedFiles.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstddef>
#include <fstream>
#include <string_view>
#include <system_error>
#include <utility>

#include "platform/PlatformDefines.h"
#include "update/Utf8Path.h"
#if SCFA_PLATFORM_ANDROID // setxattr, for the mark Android's storage manager reads
#include <sys/xattr.h>
#endif

namespace
{
  /** In a folder of the cache: how many files Install left there (Whole). */
  constexpr const char* kWholeFile = ".whole";

  /** The files in `folder` and below, without that one. */
  std::size_t CountFiles(
    const std::filesystem::path& folder
  )
  {
    std::size_t files = 0;
    std::error_code error;
    for (std::filesystem::recursive_directory_iterator it(folder, error), end; !error && it != end;
         it.increment(error)) {
      std::error_code ignored;
      files += it->is_regular_file(ignored) && it->path().filename() != kWholeFile ? 1 : 0;
    }
    return files;
  }

  /** Whether FAF's init file mounts the file at `path` of a map or mod somewhere else than in its folder. */
  bool MountedElsewhere(
    std::string path
  )
  {
    std::ranges::transform(path, path.begin(), [](const unsigned char c) {
      return c == '\\' ? '/' : static_cast<char>(std::tolower(c));
    });
    for (const std::string_view top : {"sounds/", "movies/", "custom-strategic-icons/", "custom-strategic-icons.scd"}) {
      if (path.starts_with(top)) {
        return true;
      }
    }
    return false;
  }

  bool HasFolder(
    const std::filesystem::path& folder,
    const std::string& name
  )
  {
    std::error_code error;
    return std::filesystem::is_directory(folder / moho::PathFromUtf8(name), error);
  }
} // namespace

const std::filesystem::path& moho::fetched::Place(
  const Folders& folders,
  const std::vector<std::string>& files,
  const bool forGame
)
{
  return !forGame || std::ranges::any_of(files, MountedElsewhere) ? folders.own : folders.cache;
}

std::filesystem::path moho::fetched::Find(
  const Folders& folders,
  const std::string& name
)
{
  const bool cached = !HasFolder(folders.own, name) && HasFolder(folders.cache, name);
  return (cached ? folders.cache : folders.own) / PathFromUtf8(name);
}

std::vector<std::filesystem::path> moho::fetched::BringBack(
  const std::filesystem::path& vault
)
{
  namespace fs = std::filesystem;
  const fs::path product = vault.parent_path().filename() / vault.filename();
  const fs::path games = vault.parent_path().parent_path();
  std::vector<fs::path> found;
  std::error_code error;
  for (fs::directory_iterator it(games.parent_path(), error), end; !error && it != end; it.increment(error)) {
    if (it->path().filename() == games.filename()) {
      continue;
    }
    for (const char* const kind : {"maps", "mods"}) {
      std::error_code none; // most folders beside it have nothing of the game's
      for (fs::directory_iterator own(it->path() / product / kind, none), last; !none && own != last;
           own.increment(none)) {
        if (std::error_code ignored; own->is_directory(ignored)) {
          found.push_back(own->path());
        }
      }
    }
  }
  std::vector<fs::path> moved;
  for (const fs::path& folder : found) {
    const fs::path target = vault / folder.parent_path().filename() / folder.filename();
    std::error_code failed;
    if (fs::exists(target, failed) || failed) {
      continue;
    }
    fs::create_directories(target.parent_path(), failed);
    fs::rename(folder, target, failed);
    if (!failed) {
      moved.push_back(target);
    }
  }
  return moved;
}

bool moho::fetched::Cached(
  const Folders& folders,
  const std::filesystem::path& folder
)
{
  return folders.cache != folders.own && folder.parent_path() == folders.cache;
}

std::expected<std::filesystem::path, std::string> moho::fetched::Install(
  const std::vector<scfa::online::ZipEntry>& entries,
  const std::string& root,
  const Folders& folders,
  const bool forGame
)
{
  std::vector<std::string> files; // each entry's path in the folder, empty for a folder
  for (const scfa::online::ZipEntry& entry : entries) {
    std::string name = entry.name.substr(root.size() + 1);
    std::ranges::replace(name, '\\', '/');
    files.push_back(name.ends_with("/") ? std::string() : std::move(name));
  }
  const std::filesystem::path& into = Place(folders, files, forGame);
  std::error_code error;
  std::filesystem::create_directories(into, error);
  const std::filesystem::path part = into / PathFromUtf8(root + ".part");
  std::filesystem::remove_all(part, error);
  for (std::size_t i = 0; i < files.size(); ++i) {
    if (files[i].empty()) {
      continue;
    }
    const std::filesystem::path file = part / PathFromUtf8(files[i]);
    std::filesystem::create_directories(file.parent_path(), error);
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out.write(entries[i].data.data(), static_cast<std::streamsize>(entries[i].data.size()));
    if (!out) {
      const std::string why = StreamFailure(); // before the cleanup below can change it
      std::filesystem::remove_all(part, error);
      return std::unexpected(Unwritable(file, why));
    }
  }
  const std::filesystem::path target = into / PathFromUtf8(root);
  std::filesystem::remove_all(target, error); // an older version
  std::filesystem::rename(part, target, error);
  if (error) {
    const std::string why = error.message(); // before the cleanup below can change it
    std::filesystem::remove_all(part, error);
    return std::unexpected(Unwritable(target, why));
  }
  if (Cached(folders, target)) {
    // Counted on the disk: an archive may name a file twice.
    std::ofstream(target / kWholeFile, std::ios::binary | std::ios::trunc) << CountFiles(target);
    KeepWhole(target);
  } else if (folders.cache != folders.own) {
    std::filesystem::remove_all(folders.cache / PathFromUtf8(root), error); // the player's is the one now
  }
  return target;
}

bool moho::fetched::Whole(
  const std::filesystem::path& folder
)
{
  std::size_t files = 0;
  return std::ifstream(folder / kWholeFile, std::ios::binary) >> files && files == CountFiles(folder);
}

void moho::fetched::KeepWhole(
  [[maybe_unused]] const std::filesystem::path& folder
)
{
#if SCFA_PLATFORM_ANDROID // what StorageManager.setCacheBehaviorGroup sets
  (void)::setxattr(folder.c_str(), "user.cache_group", "1", 1, 0);
#endif
}

std::string moho::fetched::StreamFailure()
{
  const int code = errno;
  return code != 0 ? std::generic_category().message(code) : std::string();
}

std::string moho::fetched::Unwritable(
  const std::filesystem::path& path,
  const std::string& why
)
{
  return "unwritable: " + PathToUtf8(path) + (why.empty() ? std::string() : " (" + why + ")");
}

std::expected<void, std::string> moho::fetched::WriteWhole(
  const std::filesystem::path& path,
  const std::string_view bytes
)
{
  std::error_code error;
  std::filesystem::create_directories(path.parent_path(), error);
  std::filesystem::path part = path;
  part += ".part";
  std::ofstream out(part, std::ios::binary | std::ios::trunc);
  if (!out) {
    return std::unexpected(Unwritable(part, StreamFailure()));
  }
  out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
  out.close(); // the last bytes leave the buffer only here, and a full disk may refuse just them
  if (!out) {
    const std::string why = StreamFailure(); // before the cleanup below can change it
    std::filesystem::remove(part, error);
    return std::unexpected(Unwritable(part, why));
  }
  std::filesystem::rename(part, path, error);
  if (error) {
    const std::string why = error.message(); // before the cleanup below can change it
    std::filesystem::remove(part, error);
    return std::unexpected(Unwritable(path, why));
  }
  return {};
}
