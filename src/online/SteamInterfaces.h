// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

/**
 * Added in our engine implementation (issue #560): the parts of the Steam client's interfaces that online::SteamLink
 * calls, laid out as Valve's public headers declare them (ValveSoftware/source-sdk-2013, src/public/steam:
 * isteamclient.h for "SteamClient020", isteamapps.h for "STEAMAPPS_INTERFACE_VERSION008"; CallbackMsg_t from the
 * Steamworks SDK's steam_api_internal.h). Only the order of the virtual functions matters: each is a slot in the table
 * the Steam client fills, so every function before the last one called is declared, with Valve's signature. The
 * steamclient library's exports are plain C (CreateInterface, Steam_BGetCallback, Steam_FreeLastCallback), cdecl on
 * 32-bit Windows.
 *
 * Shared with the stand-in steamclient of the tests (tests/online/FakeSteamClient.cpp).
 */

#include "platform/PlatformDefines.h"

#include <cstdint>

#if SCFA_PLATFORM_WINDOWS
#define SCFA_STEAM_CALL __cdecl
#else
#define SCFA_STEAM_CALL
#endif

namespace scfa::online::steamapi
{
  using HSteamPipe = std::int32_t;
  using HSteamUser = std::int32_t;
  using AppId = std::uint32_t;

  inline constexpr const char* kClientVersion = "SteamClient020";
  inline constexpr const char* kAppsVersion = "STEAMAPPS_INTERFACE_VERSION008";

  /** k_iSteamFriendsCallbacks + 31: the overlay opened or closed; its first byte is m_bActive. */
  inline constexpr int kGameOverlayActivated = 331;
  /** k_iSteamUtilsCallbacks + 4: Steam is closing. */
  inline constexpr int kSteamShutdown = 704;

  // Valve packs its callback structures to 8 on Windows and to 4 elsewhere (steamclientpublic.h,
  // VALVE_CALLBACK_PACK_LARGE / _SMALL).
#if SCFA_PLATFORM_WINDOWS
#pragma pack(push, 8)
#else
#pragma pack(push, 4)
#endif
  struct CallbackMsg
  {
    HSteamUser user;
    int callback;
    std::uint8_t* param;
    int paramSize;
  };
#pragma pack(pop)

  /** ISteamClient, "SteamClient020": slots 0 to 23. */
  class [[clang::lto_visibility_public]] ISteamClient
  {
  public:
    virtual HSteamPipe CreateSteamPipe() = 0;
    virtual bool BReleaseSteamPipe(HSteamPipe pipe) = 0;
    virtual HSteamUser ConnectToGlobalUser(HSteamPipe pipe) = 0;
    virtual HSteamUser CreateLocalUser(HSteamPipe* pipe, int accountType) = 0;
    virtual void ReleaseUser(HSteamPipe pipe, HSteamUser user) = 0;
    virtual void* GetISteamUser(HSteamUser user, HSteamPipe pipe, const char* version) = 0;
    virtual void* GetISteamGameServer(HSteamUser user, HSteamPipe pipe, const char* version) = 0;
    virtual void SetLocalIPBinding(const void* address, std::uint16_t port) = 0;
    virtual void* GetISteamFriends(HSteamUser user, HSteamPipe pipe, const char* version) = 0;
    virtual void* GetISteamUtils(HSteamPipe pipe, const char* version) = 0;
    virtual void* GetISteamMatchmaking(HSteamUser user, HSteamPipe pipe, const char* version) = 0;
    virtual void* GetISteamMatchmakingServers(HSteamUser user, HSteamPipe pipe, const char* version) = 0;
    virtual void* GetISteamGenericInterface(HSteamUser user, HSteamPipe pipe, const char* version) = 0;
    virtual void* GetISteamUserStats(HSteamUser user, HSteamPipe pipe, const char* version) = 0;
    virtual void* GetISteamGameServerStats(HSteamUser user, HSteamPipe pipe, const char* version) = 0;
    virtual void* GetISteamApps(HSteamUser user, HSteamPipe pipe, const char* version) = 0;
    virtual void* GetISteamNetworking(HSteamUser user, HSteamPipe pipe, const char* version) = 0;
    virtual void* GetISteamRemoteStorage(HSteamUser user, HSteamPipe pipe, const char* version) = 0;
    virtual void* GetISteamScreenshots(HSteamUser user, HSteamPipe pipe, const char* version) = 0;
    virtual void* GetISteamGameSearch(HSteamUser user, HSteamPipe pipe, const char* version) = 0;
    virtual void RunFrame() = 0;
    virtual std::uint32_t GetIPCCallCount() = 0;
    virtual void SetWarningMessageHook(void* hook) = 0;
    virtual bool BShutdownIfAllPipesClosed() = 0;

  protected:
    ~ISteamClient() = default;
  };

  /** ISteamApps, "STEAMAPPS_INTERFACE_VERSION008": slots 0 to 6. */
  class [[clang::lto_visibility_public]] ISteamApps
  {
  public:
    virtual bool BIsSubscribed() = 0;
    virtual bool BIsLowViolence() = 0;
    virtual bool BIsCybercafe() = 0;
    virtual bool BIsVACBanned() = 0;
    virtual const char* GetCurrentGameLanguage() = 0;
    virtual const char* GetAvailableGameLanguages() = 0;
    virtual bool BIsSubscribedApp(AppId app) = 0;

  protected:
    ~ISteamApps() = default;
  };

  using CreateInterfaceFn = void*(SCFA_STEAM_CALL*)(const char* version, int* returnCode);
  using GetCallbackFn = bool(SCFA_STEAM_CALL*)(HSteamPipe pipe, CallbackMsg* message, std::int32_t* ignored);
  using FreeLastCallbackFn = bool(SCFA_STEAM_CALL*)(HSteamPipe pipe);
} // namespace scfa::online::steamapi
