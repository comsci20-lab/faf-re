// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (issue #560): see SteamStatus.h.

#include "moho/app/SteamStatus.h"

#include "scfa/core/utils/Logging.h"
#include "lua/LuaObject.h"
#include "moho/misc/StartupHelpers.h"
#include "online/SteamLink.h"
#include "platform/EnvNames.h"

#include <chrono>
#include <cstdlib>
#include <future>
#include <memory>
#include <mutex>
#include <optional>
#include <string>

namespace moho
{
  namespace
  {
    using scfa::online::SteamClientFiles;
    using scfa::online::SteamLink;
    using Clock = std::chrono::steady_clock;

    /** Between tries while no Steam answers or no account is signed in. */
    constexpr std::chrono::seconds kRetry{30};

    struct SteamService
    {
      std::unique_ptr<SteamLink> link;
      bool disabled = false; ///< /nosteam or a test run: nothing for this run
      bool overlayTried = false;
      Clock::time_point checkAt{};
      Clock::time_point retryAt{};
      /**
       * A retry running on its own thread. The Steam library's CreateSteamPipe waits about 5 s when it can't reach the
       * client, and a retry from the frame froze the game and its music that long every kRetry. While one runs, only
       * that thread touches `link`.
       */
      std::future<void> retry;
    };

    SteamService& Service()
    {
      // Stopped before the end by `STEAM_Stop`.
      static SteamService service;
      return service;
    }

    std::string Setting(
      const char* const name
    )
    {
      const char* const value = std::getenv(name);
      return value != nullptr ? value : "";
    }

    /** An on/off profile option; `fallback` when the profile never set it (a toggle never touched reads nil). */
    bool OptionOn(
      const char* const key,
      const bool fallback
    )
    {
      IUserPrefs* const prefs = USER_GetPreferences();
      if (prefs == nullptr) {
        return fallback;
      }
      const std::lock_guard<std::recursive_mutex> lock(USER_PreferencesLock()); // #247
      const LuaPlus::LuaObject value = prefs->LookupCurrentOption(key);
      if (value.IsBoolean()) {
        return value.GetBoolean();
      }
      if (value.IsNumber()) {
        return value.GetNumber() != 0.0;
      }
      return fallback;
    }

    /** The Steam client to use: the test's stand-in, else the one running on this computer. */
    std::optional<SteamClientFiles> FindSteam()
    {
      static const std::string client = Setting(SCFA_ENV("STEAM_CLIENT_LIBRARY"));
      if (!client.empty()) {
        static const std::string overlay = Setting(SCFA_ENV("STEAM_OVERLAY_LIBRARY"));
        return SteamClientFiles{client, overlay};
      }
      return scfa::online::FindRunningSteam();
    }

    void LogLine(
      const char* const line
    )
    {
      scfa::Logf("%s", line);
    }

    SteamLink& Link(
      SteamService& s
    )
    {
      if (!s.link) {
        s.link = std::make_unique<SteamLink>(scfa::online::kForgedAllianceSteamAppId);
        s.link->SetLog(&LogLine);
      }
      return *s.link;
    }

    /** One try at the connection; the overlay with the first that works, while no device exists. */
    void TryConnect(
      SteamService& s,
      const bool loadOverlay
    )
    {
      s.retryAt = Clock::now() + kRetry;
      const std::optional<SteamClientFiles> files = FindSteam();
      SteamLink& link = Link(s);
      if (!files.has_value()) {
        return;
      }
      if (link.Connect(*files) == SteamLink::State::Connected && loadOverlay && !s.overlayTried) {
        s.overlayTried = true;
        (void)link.LoadOverlay(*files);
      }
    }

    /** A later try (no overlay then: the device exists), on its own thread; the frame goes on meanwhile. */
    void StartRetry(
      SteamService& s
    )
    {
      s.retryAt = Clock::now() + kRetry;
      const std::optional<SteamClientFiles> files = FindSteam();
      if (!files.has_value()) {
        return; // no Steam running: nothing that could wait
      }
      SteamLink& link = Link(s);
      s.retry = std::async(std::launch::async, [&link, files = *files] {
        (void)link.Connect(files);
      });
    }

    /** True while a retry still runs; a finished one is collected. */
    bool RetryRunning(
      SteamService& s
    )
    {
      if (!s.retry.valid()) {
        return false;
      }
      if (s.retry.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
        return true;
      }
      s.retry.get();
      return false;
    }

    /** Waits for a running retry, before the link is changed from this thread. */
    void FinishRetry(
      SteamService& s
    )
    {
      if (s.retry.valid()) {
        s.retry.get();
      }
    }
  } // namespace

  void STEAM_Disable()
  {
    SteamService& s = Service();
    FinishRetry(s);
    if (s.link) {
      s.link->Disconnect();
    }
    s.disabled = true;
  }

  void STEAM_Start()
  {
    SteamService& s = Service();
    if (s.disabled) {
      return;
    }
    // Test runs, as the Discord status tells them (OnlineLauncher.cpp UpdateDiscord): an autotest, or a fixed token.
    const bool testRun =
      !Setting(SCFA_ENV("ONLINE_AUTOTEST")).empty() || !Setting(SCFA_ENV("ONLINE_ACCESS_TOKEN_FILE")).empty();
    const bool standIn = !Setting(SCFA_ENV("STEAM_CLIENT_LIBRARY")).empty();
    if (CFG_GetArgOption("/nosteam", 0, nullptr) || (testRun && !standIn)) {
      s.disabled = true;
      scfa::Logf("steam: left alone for this run");
      return;
    }
    if (!OptionOn("scfa_steam_status", true)) {
      scfa::Logf("steam: turned off in the options");
      return;
    }
    const bool overlay = OptionOn("scfa_steam_overlay", true);
    Link(s).PrepareEnvironment(overlay);
    TryConnect(s, overlay);
    if (s.link->GetState() != SteamLink::State::Connected) {
      scfa::Logf(
        "steam: not connected (%s); tried again every %d s",
        scfa::online::SteamStateName(s.link->GetState()),
        static_cast<int>(kRetry.count())
      );
    }
  }

  void STEAM_Frame()
  {
    SteamService& s = Service();
    if (s.disabled) {
      return;
    }
    const Clock::time_point now = Clock::now();
    if (now < s.checkAt) {
      return;
    }
    s.checkAt = now + std::chrono::seconds(1);
    if (RetryRunning(s)) {
      return;
    }

    if (!OptionOn("scfa_steam_status", true)) {
      if (s.link && s.link->GetState() == SteamLink::State::Connected) {
        scfa::Logf("steam: turned off in the options");
        s.link->Disconnect();
      }
      return;
    }
    SteamLink& link = Link(s);
    switch (link.GetState()) {
    case SteamLink::State::Connected:
      link.Poll();
      return;
    case SteamLink::State::NotOwned:
      return; // the account won't own it later in this run
    case SteamLink::State::Off:
      if (s.retryAt == Clock::time_point{}) {
        // Turned on after the start: the ids the start leaves out.
        link.PrepareEnvironment(false);
      }
      break;
    default:
      break;
    }
    if (now >= s.retryAt) {
      StartRetry(s); // the device exists: too late for the overlay
    }
  }

  void STEAM_Stop()
  {
    SteamService& s = Service();
    FinishRetry(s);
    if (s.link) {
      s.link->Disconnect();
    }
    s.disabled = true; // no reconnect from a frame after this
  }
} // namespace moho
