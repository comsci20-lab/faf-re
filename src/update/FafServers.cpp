// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: the FAF servers and the game's sign-in
// folder (FafServers.h).

#include "update/FafServers.h"

#include <cstdlib>
#include <fstream>
#include <system_error>

#include "platform/EnvNames.h"
#include "platform/PlatformDefines.h"
#include "update/Utf8Path.h"

namespace scfa::update
{
  namespace
  {
    constexpr FafServer kServers[] = {
      {"main",
       "FAF",
       "https://hydra.faforever.com",
       "https://api.faforever.com",
       "https://user.faforever.com",
       "https://content.faforever.com",
       "https://replay.faforever.com",
       "https://direct.faforever.com",
       "wss://chat.faforever.com",
       "game.token",
       "game.account"},
      {"test",
       "FAF test server",
       "https://hydra.faforever.xyz",
       "https://api.faforever.xyz",
       "https://user.faforever.xyz",
       "https://content.faforever.xyz",
       "https://replay.faforever.xyz",
       "https://direct.faforever.xyz",
       "wss://chat.faforever.xyz",
       "game-test.token",
       "game-test.account"},
    };

    std::string Setting(
      const char* const name
    )
    {
      const char* const value = std::getenv(name);
      return value != nullptr ? value : "";
    }
  } // namespace

  std::span<const FafServer> FafServers() noexcept
  {
    return kServers;
  }

  const FafServer& FafServerNamed(
    const std::string_view name
  ) noexcept
  {
    for (const FafServer& server : kServers) {
      if (name == server.name) {
        return server;
      }
    }
    return kServers[0];
  }

  std::string ReadServerChoice(
    const std::filesystem::path& dataFolder
  )
  {
    std::ifstream in(dataFolder / "server.txt", std::ios::binary);
    std::string name;
    std::getline(in, name);
    while (!name.empty() && (name.back() == '\r' || name.back() == ' ')) {
      name.pop_back();
    }
    return name.empty() ? std::string("main") : name;
  }

  std::filesystem::path GameDataFolder()
  {
    std::filesystem::path base;
    for (const char* name : {"LOCALAPPDATA", "XDG_DATA_HOME"}) {
      if (std::filesystem::path folder = moho::PathFromEnv(name); !folder.empty()) {
        base = std::move(folder);
        break;
      }
    }
    if (base.empty()) {
      const std::filesystem::path home = moho::PathFromEnv("HOME");
      base = (home.empty() ? std::filesystem::path(".") : home) / ".local" / "share";
    }
    const std::filesystem::path folder = base / "scfa-re" / "online";
    const std::filesystem::path old = base / "faf-re" / "online";
    std::error_code error;
    if (!std::filesystem::exists(folder, error) && std::filesystem::is_directory(old, error)) {
      std::filesystem::create_directories(folder.parent_path(), error);
      std::filesystem::rename(old, folder, error);
      if (error) {
        return old;
      }
    }
    return folder;
  }

  std::filesystem::path GameCacheFolder()
  {
#if SCFA_PLATFORM_ANDROID // a phone's storage fills up; a desktop has no system that would empty this folder
    static const std::filesystem::path folder = CacheFolderIn(moho::PathFromEnv("XDG_CACHE_HOME"), GameDataFolder());
    return folder;
#else
    return GameDataFolder();
#endif
  }

  std::filesystem::path CacheFolderIn(
    const std::filesystem::path& cache,
    const std::filesystem::path& data
  )
  {
    if (cache.empty()) {
      return data;
    }
    const std::filesystem::path folder = cache / "scfa-re" / "online";
    for (const char* name : {"gamefiles", "map_generator", "partial", "replays", "thumbnails"}) {
      std::error_code error;
      if (!std::filesystem::is_directory(data / name, error)) {
        continue;
      }
      std::filesystem::create_directories(folder, error);
      std::filesystem::rename(data / name, folder / name, error);
      if (error) {
        // It is in the cache already, or can't go there: it can be had again.
        std::filesystem::remove_all(data / name, error);
      }
    }
    return folder;
  }

  scfa::online::FafEndpoints GameEndpoints(
    const FafServer& server
  )
  {
    scfa::online::FafEndpoints endpoints;
    endpoints.oauthUrl = server.oauth;
    endpoints.apiUrl = server.api;
    if (const std::string oauth = Setting(SCFA_ENV("ONLINE_OAUTH")); !oauth.empty()) {
      endpoints.oauthUrl = oauth;
    }
    if (const std::string api = Setting(SCFA_ENV("ONLINE_API")); !api.empty()) {
      endpoints.apiUrl = api;
    }
    endpoints.scopes = "openid offline public_profile lobby upload_mod";
    endpoints.tokenDescription = "scfa-re game login";
    endpoints.approveWho = "the game";
    return endpoints;
  }
} // namespace scfa::update
