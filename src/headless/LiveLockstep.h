// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

// Engine addition (issue #529), not in the binary: headless as one player of a live lockstep game, for
// measuring the peer-to-peer design against the dedicated server in the same runs. Every player is a
// headless process started with the same match file the server takes (`server --match`); each builds the
// launch itself as a lobby does (`BuildLaunchInfo`), links every other player over the game's own native
// links (netlink::Link on libjuice, as /nativenet does), and plays from beat 1. Its own orders come from a
// schedule file shared with the server's test player (`scfa_server_probe --orders`), and it logs, per order,
// when it was given, the beat it was put in and when that beat was shown, and per beat, when it was shown.
//
// Signalling goes through files in a folder every player can read (`--live-signal-dir`): the lab runs all
// players on one machine, in network namespaces that share the file system. Built only where headless links
// scfa_netlink (SCFA_HEADLESS_LIVE); elsewhere `LIVE_Available` is false.

#include <cstdint>
#include <expected>
#include <memory>
#include <string>

namespace moho
{
  struct SWldSessionInfo;
  class ISTIDriver;
  struct SSyncData;
} // namespace moho

namespace scfa::headless
{
  struct SLiveOptions
  {
    std::string matchPath;      // --live-match: the server's match file
    int uid = 0;                // --live-uid: this player's OwnerID in it
    std::string signalDir;      // --live-signal-dir: ICE signalling, one file per message
    std::string bindAddress;    // --live-bind: host candidates bind here (empty: every interface)
    std::string iceServersPath; // --live-ice-servers: a JSON list of {urls, username, credential}
    bool forceRelay = false;    // --live-relay: relayed candidates only
    double connectSeconds = 90; // --live-connect-seconds: give up if a link isn't up by then
    std::string ordersPath;     // --orders: the order schedule (tools/netcompare/schedule.py)
    std::string orderLogPath;   // --order-log: one line per order
    std::string beatLogPath;    // --beat-log: one line per beat shown
    std::string linkLogPath;    // --link-log: each link's figures every second
    int stopBeat = 0;           // --stop-beat: end after this beat (0: the game's end)
    std::string recordPath; // --record: record this player's replay there (a restored game's goes on from its save's)
  };

  struct SLiveSetup
  {
    std::unique_ptr<moho::SWldSessionInfo> sessionInfo;
    int army = -1; // this player's army, the session's focus
  };

  [[nodiscard]] bool LIVE_Available() noexcept;

  /** Loads the match, links every other player and builds this player's session. Blocks until every link is up. */
  [[nodiscard]] std::expected<SLiveSetup, std::string> LIVE_Setup(const SLiveOptions& options);

  /** Main thread, every pass of the runner's loop: gives the orders that are due. */
  void LIVE_OnFrame(moho::ISTIDriver& driver);

  /** Main thread, each sync packet (a beat this player now shows). */
  void LIVE_OnSync(const moho::SSyncData& packet);

  /** True once `--stop-beat` has been shown. */
  [[nodiscard]] bool LIVE_Done() noexcept;

  /** Writes the logs' summaries and closes the links. */
  void LIVE_Finish();
} // namespace scfa::headless
