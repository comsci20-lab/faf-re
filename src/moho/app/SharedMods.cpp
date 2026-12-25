// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include "moho/app/SharedMods.h"

#include <fstream>
#include <iterator>
#include <system_error>

#include "update/Utf8Path.h"

namespace
{
  namespace fs = std::filesystem;

  /**
   * Puts back the player's folders in `aside`, which a start that was cut off or a failed move left there: into `into`,
   * where theirs is missing. Where one of the name is, the new one got in, and theirs goes. What can't be put back
   * stays for the next start. Gives those it put back.
   */
  std::vector<fs::path> PutBack(
    const fs::path& aside,
    const fs::path& into
  )
  {
    std::error_code ignored;
    std::vector<fs::path> back;
    std::vector<fs::path> folders;
    for (fs::directory_iterator entry(aside, ignored), end; !ignored && entry != end; entry.increment(ignored)) {
      folders.push_back(entry->path());
    }
    for (const fs::path& folder : folders) {
      const fs::path target = into / folder.filename();
      if (fs::exists(target, ignored)) {
        fs::remove_all(folder, ignored);
      } else {
        fs::create_directories(into, ignored);
        std::error_code failed;
        fs::rename(folder, target, failed);
        if (!failed) {
          back.push_back(target);
        }
      }
    }
    fs::remove(aside, ignored); // only when it is empty
    return back;
  }

  /**
   * Moves `folder` to `target`; `replaced` holds the one that was there meanwhile, and only when it can't be put back
   * is it still there afterwards. An error says that `folder` isn't in.
   */
  std::error_code Replace(
    const fs::path& folder,
    const fs::path& target,
    const fs::path& replaced
  )
  {
    std::error_code error;
    std::error_code ignored;
    if (fs::exists(target, ignored)) {
      fs::create_directories(replaced.parent_path(), ignored);
      fs::rename(target, replaced, error);
      if (error) {
        return error;
      }
    }
    fs::rename(folder, target, error);
    if (error) {
      fs::rename(replaced, target, ignored);
    } else {
      fs::remove_all(replaced, ignored);
    }
    return error;
  }
} // namespace

moho::shared_mods::Taken moho::shared_mods::Take(
  const std::filesystem::path& from,
  const std::filesystem::path& into
)
{
  const fs::path aside = fs::path(from) += kAsideSuffix;
  Taken taken;
  taken.back = PutBack(aside, into);
  {
    std::ifstream in(from / kListName, std::ios::binary);
    if (!in) {
      return taken;
    }
    taken.list.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
  }
  std::error_code error;
  fs::create_directories(into, error);
  std::vector<fs::path> folders;
  for (fs::directory_iterator entry(from, error), end; !error && entry != end; entry.increment(error)) {
    if (entry->is_directory()) {
      folders.push_back(entry->path());
    }
  }
  for (const fs::path& folder : folders) {
    const fs::path target = into / folder.filename();
    if (const std::error_code failed = Replace(folder, target, aside / folder.filename())) {
      taken.problems.push_back(PathToUtf8(folder.filename()) + ": " + failed.message());
    } else {
      taken.folders.push_back(target);
      std::erase(taken.back, target);
    }
  }
  // Also what couldn't be moved: the next start would fail on it again. `aside` stays while a folder of the player's is
  // still in it (PutBack).
  fs::remove_all(from, error);
  fs::remove(aside, error);
  return taken;
}
