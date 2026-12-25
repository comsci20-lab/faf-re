// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: the FAF servers the game signs in to and where it keeps its sign-in, shared by
// the game's launcher (moho/app/OnlineLauncher.cpp) and scfa-re-setup (tools/setup), which signs in for the game and
// hands the sign-in to it in the same file (issue #648).

#include <filesystem>
#include <span>
#include <string>
#include <string_view>

#include "online/FafAuth.h"

namespace scfa::update
{
  /**
   * One FAF server: the main one players use, or FAF's test server, with the addresses FAF's client config lists for
   * them (content.faforever.com/dfc-config.json). Each keeps its own sign-in (token file): an account and its tokens
   * on one are not the other's. Beside it, the account's name (account file, plain text), so the launcher can show
   * whose sign-in each server keeps while the other one is in use.
   */
  struct FafServer
  {
    const char* name; ///< "main" or "test", as FafOnline_SetServer takes it
    const char* title;
    const char* oauth;
    const char* api;
    const char* user;
    const char* content;
    const char* replay;
    const char* website; ///< FAF's website (its news posts)
    const char* chat;
    const char* tokenFile;
    const char* accountFile;
  };

  /** Every server, the main one first. */
  [[nodiscard]] std::span<const FafServer> FafServers() noexcept;

  /** The server of that name; the main one for any other name. */
  [[nodiscard]] const FafServer& FafServerNamed(std::string_view name) noexcept;

  /** The server the player chose: server.txt in `dataFolder`'s first line, "main" when there is none. */
  [[nodiscard]] std::string ReadServerChoice(const std::filesystem::path& dataFolder);

  /**
   * Where the game keeps its sign-in: %LOCALAPPDATA%, $XDG_DATA_HOME or ~/.local/share, then scfa-re/online. A build
   * before 2026-12-08 kept it in faf-re/online: that folder is moved over the first time.
   */
  [[nodiscard]] std::filesystem::path GameDataFolder();

  /**
   * Where the game keeps what it can get again: replays and other versions' game files it downloaded, the map generator
   * and its maps, pictures. On Android the app's cache ($XDG_CACHE_HOME, set by ClientMainPosix.cpp), which the player
   * empties in the system's settings and the system itself when the storage runs low; elsewhere GameDataFolder().
   */
  [[nodiscard]] std::filesystem::path GameCacheFolder();

  /** scfa-re/online in `cache`, with what an earlier build kept of it in `data` moved over. */
  [[nodiscard]] std::filesystem::path
  CacheFolderIn(const std::filesystem::path& cache, const std::filesystem::path& data);

  /**
   * How the game signs in to `server`: its addresses, the FAF client's id, the lobby and mod upload scopes, and the
   * label its token is sealed under.
   */
  [[nodiscard]] scfa::online::FafEndpoints GameEndpoints(const FafServer& server);
} // namespace scfa::update
