// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The stand-in steamclient of SteamLinkTests.cpp (FakeSteamClient.h).

#include "FakeSteamClient.h"

#include "online/SteamInterfaces.h"
#include "platform/PlatformDefines.h"

#include <cstdlib>
#include <cstring>

#if SCFA_PLATFORM_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#define FAKE_STEAM_EXPORT extern "C" __declspec(dllexport)
#else
#define FAKE_STEAM_EXPORT extern "C" __attribute__((visibility("default")))
#endif

namespace
{
  using namespace scfa::online::steamapi;

  FakeSteamControl gControl;
  bool gOutstanding = false;
  std::uint8_t gParam[8] = {};

  void ReadEnv(
    const char* const name,
    char (&out)[32]
  )
  {
    std::memset(out, 0, sizeof(out));
#if SCFA_PLATFORM_WINDOWS
    // The process's block, as the real steamclient reads it (this library may have a CRT of its own).
    (void)::GetEnvironmentVariableA(name, out, sizeof(out) - 1);
#else
    if (const char* const value = std::getenv(name)) {
      std::strncpy(out, value, sizeof(out) - 1);
    }
#endif
  }

  class FakeApps final : public ISteamApps
  {
  public:
    bool BIsSubscribed() override
    {
      return gControl.owned;
    }
    bool BIsLowViolence() override
    {
      return false;
    }
    bool BIsCybercafe() override
    {
      return false;
    }
    bool BIsVACBanned() override
    {
      return false;
    }
    const char* GetCurrentGameLanguage() override
    {
      return "english";
    }
    const char* GetAvailableGameLanguages() override
    {
      return "english";
    }
    bool BIsSubscribedApp(
      const AppId app
    ) override
    {
      gControl.askedApp = app;
      return gControl.owned;
    }
  };

  FakeApps gApps;

  class FakeClient final : public ISteamClient
  {
  public:
    HSteamPipe CreateSteamPipe() override
    {
      if (gControl.refusePipe) {
        return 0;
      }
      ReadEnv("SteamAppId", gControl.appIdAtPipe);
      ReadEnv("SteamGameId", gControl.gameIdAtPipe);
      ++gControl.pipesCreated;
      ++gControl.pipesOpen;
      return gControl.pipesCreated;
    }
    bool BReleaseSteamPipe(
      HSteamPipe
    ) override
    {
      --gControl.pipesOpen;
      return true;
    }
    HSteamUser ConnectToGlobalUser(
      HSteamPipe
    ) override
    {
      if (gControl.noUser) {
        return 0;
      }
      ++gControl.usersConnected;
      return 1;
    }
    HSteamUser CreateLocalUser(
      HSteamPipe*,
      int
    ) override
    {
      return 0;
    }
    void ReleaseUser(
      HSteamPipe,
      HSteamUser
    ) override
    {
      ++gControl.usersReleased;
    }
    void* GetISteamUser(
      HSteamUser,
      HSteamPipe,
      const char*
    ) override
    {
      return nullptr;
    }
    void* GetISteamGameServer(
      HSteamUser,
      HSteamPipe,
      const char*
    ) override
    {
      return nullptr;
    }
    void SetLocalIPBinding(
      const void*,
      std::uint16_t
    ) override
    {}
    void* GetISteamFriends(
      HSteamUser,
      HSteamPipe,
      const char*
    ) override
    {
      return nullptr;
    }
    void* GetISteamUtils(
      HSteamPipe,
      const char*
    ) override
    {
      return nullptr;
    }
    void* GetISteamMatchmaking(
      HSteamUser,
      HSteamPipe,
      const char*
    ) override
    {
      return nullptr;
    }
    void* GetISteamMatchmakingServers(
      HSteamUser,
      HSteamPipe,
      const char*
    ) override
    {
      return nullptr;
    }
    void* GetISteamGenericInterface(
      HSteamUser,
      HSteamPipe,
      const char*
    ) override
    {
      return nullptr;
    }
    void* GetISteamUserStats(
      HSteamUser,
      HSteamPipe,
      const char*
    ) override
    {
      return nullptr;
    }
    void* GetISteamGameServerStats(
      HSteamUser,
      HSteamPipe,
      const char*
    ) override
    {
      return nullptr;
    }
    void* GetISteamApps(
      HSteamUser,
      HSteamPipe,
      const char* const version
    ) override
    {
      return std::strcmp(version, kAppsVersion) == 0 ? &gApps : nullptr;
    }
    void* GetISteamNetworking(
      HSteamUser,
      HSteamPipe,
      const char*
    ) override
    {
      return nullptr;
    }
    void* GetISteamRemoteStorage(
      HSteamUser,
      HSteamPipe,
      const char*
    ) override
    {
      return nullptr;
    }
    void* GetISteamScreenshots(
      HSteamUser,
      HSteamPipe,
      const char*
    ) override
    {
      return nullptr;
    }
    void* GetISteamGameSearch(
      HSteamUser,
      HSteamPipe,
      const char*
    ) override
    {
      return nullptr;
    }
    void RunFrame() override {}
    std::uint32_t GetIPCCallCount() override
    {
      return 0;
    }
    void SetWarningMessageHook(
      void*
    ) override
    {}
    bool BShutdownIfAllPipesClosed() override
    {
      ++gControl.shutdownChecks;
      return gControl.pipesOpen == 0;
    }
  };

  FakeClient gClient;
} // namespace

FAKE_STEAM_EXPORT void* SCFA_STEAM_CALL CreateInterface(
  const char* const version,
  int* const returnCode
)
{
  const bool known = std::strcmp(version, kClientVersion) == 0;
  if (returnCode != nullptr) {
    *returnCode = known ? 0 : 1;
  }
  return known ? static_cast<ISteamClient*>(&gClient) : nullptr;
}

FAKE_STEAM_EXPORT bool SCFA_STEAM_CALL Steam_BGetCallback(
  const HSteamPipe pipe,
  CallbackMsg* const message,
  std::int32_t*
)
{
  if (pipe == 0 || gControl.queuedCount == 0) {
    return false;
  }
  if (gOutstanding) {
    gControl.takenWithoutFree = true;
  }
  gOutstanding = true;
  ++gControl.callbacksTaken;
  gParam[0] = gControl.queuedFirstByte[0];
  message->user = 1;
  message->callback = gControl.queued[0];
  message->param = gParam;
  message->paramSize = static_cast<int>(sizeof(gParam));
  return true;
}

FAKE_STEAM_EXPORT bool SCFA_STEAM_CALL Steam_FreeLastCallback(
  const HSteamPipe
)
{
  if (!gOutstanding) {
    return false;
  }
  gOutstanding = false;
  ++gControl.callbacksFreed;
  --gControl.queuedCount;
  std::memmove(gControl.queued, gControl.queued + 1, sizeof(int) * static_cast<std::size_t>(gControl.queuedCount));
  std::memmove(gControl.queuedFirstByte, gControl.queuedFirstByte + 1, static_cast<std::size_t>(gControl.queuedCount));
  return true;
}

FAKE_STEAM_EXPORT FakeSteamControl* FakeSteam_Control()
{
  return &gControl;
}
