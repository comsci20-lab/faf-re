// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "remote/net/RoomSignals.h"
#include "remote/net/UdpSocket.h"

namespace moho
{
  class INetConnector;
  class RRuleGameRules;
} // namespace moho

// Added in our engine implementation, server mode (docs/reference/SWITCHES.md, "Server mode"): the
// client's entry into a server-authoritative session. Built only with SCFA_SERVER_MODE;
// without `/connectserver` on the command line, the client takes every lockstep startup path
// exactly as before.

namespace scfa::remote
{
  /** What `/connectserver <host:port> /servertoken <token>` asks for. */
  struct SServerConnectRequest
  {
    std::string endpoint;     // as given on the command line, for messages
    net::IpAddress address{}; // IPv6, or IPv4 as ::ffff:a.b.c.d (remote/net/UdpSocket.h)
    std::uint16_t port{};
    std::string token;
    std::int32_t uid{}; // `/serveruid`: the player the token was made for (the handshake names both)
    // The player's own name, as the launcher they signed in with knows it: their name in a player-hosted lobby, where
    // the server's is the seat's ("Player 2"). Empty: the server's.
    std::string playerName;
    // Issue #721, `/fallbackserver`: a second simulating player that serves this player too, as address and port; the
    // game goes on with it when its own host falls silent. Empty: none.
    std::string fallback;
  };

  enum class EServerConnectArgs
  {
    Absent, // no `/connectserver`: a lockstep session
    Valid,
    Invalid, // the error text says why
  };

  /**
   * Reads `/connectserver` and `/servertoken` from the command line. `/servertoken` without `/connectserver` counts as
   * absent.
   */
  [[nodiscard]] EServerConnectArgs ReadServerConnectArgs(SServerConnectRequest& request, std::string& error);

  /**
   * Plan WP12.2: one connection string's parts, as a launcher hands them over (the switches, or launcher link's
   * `JoinServer address token uid`), checked as the switches are: an IPv4 `a.b.c.d:port`.
   */
  [[nodiscard]] std::expected<void, std::string> MakeServerConnectRequest(
    std::string_view endpoint,
    std::string_view token,
    std::int32_t uid,
    SServerConnectRequest& request
  );

  /** Plan WP12.2: a launcher command that makes. */
  [[nodiscard]] bool IsPeerLinkCommand(std::string_view command);

  /** The launcher link command a launcher sends in place of `CreateLobby` to put this game on a game server (plan
   * WP12.2). */
  inline constexpr const char* kJoinServerCommand = "JoinServer";
  /** The game's answer to it: `ServerSession <"connected" | "failed" | "refused"> <why>`, never the token. */
  inline constexpr const char* kServerSessionCommand = "ServerSession";

  enum class EServerSessionStart
  {
    NotRequested, // no `/connectserver`: the caller continues with the lockstep paths
    Started,
    Failed, // the player has been told why; the caller exits
  };

  /**
   * Called first by the startup session selection (`InitializeSessionFromCommandLine`). Once `/connectserver` is given,
   * startup never falls back to a lockstep path.
   */
  [[nodiscard]] EServerSessionStart StartServerSessionFromCommandLine(bool (*startLobbyUi)());

  /**
   * Plan WP12.2: the same from a checked request (`MakeServerConnectRequest`), for a launcher's `JoinServer`: the
   * channel to the server (waiting up to 15 s for its answer), then `startLobbyUi`.
   */
  [[nodiscard]] EServerSessionStart
  StartServerSession(const SServerConnectRequest& request, bool (*startLobbyUi)(), std::string& error);

  /**
   * Added in our engine implementation (in-game launcher): the same start in steps, so the game's frames go on while
   * the server answers.
   */
  [[nodiscard]] bool BeginServerSession(const SServerConnectRequest& request, std::string& error);
  [[nodiscard]] EServerSessionStart PollServerSession(bool (*startLobbyUi)(), std::string& error);
  /**
   * Added in our engine implementation (issue #802): while that start waits for a server a player hosts: the STUN
   * servers its socket asks and where else the server may be reached; what the STUN servers saw. Each frame.
   */
  [[nodiscard]] std::vector<net::SEndpoint>
  MeetServerSession(const std::vector<net::SEndpoint>& stunServers, const std::vector<net::SEndpoint>& host);

  /** A server session was started in this process (from the command line or a launcher's `JoinServer`). */
  [[nodiscard]] bool ServerSessionStarted();

  /**
   * Added in our engine implementation (in-game launcher): the session ends without the process: what the game still
   * has for the server (the driver's `Leaving`) goes out for up to `flushMs`, the channel closes.
   */
  void EndServerSession(int flushMs = 300);

  /** At the end of the game: the session stays for what still points at it, but nothing keeps its link up any more. */
  void StopServerSessionThreads();

  /**
   * Plan WP2.12: the server's next lobby signal (remote/net/RoomSignals.h), if it is next in line: the lobby's own
   * frames after it wait until it has been taken. False outside a server session.
   */
  [[nodiscard]] bool TakeServerLobbySignal(net::SRoomSignal& signal);
  /** The lobby's connection to `uid` ends (`ConnLostEof`): the server said that participant left. */
  void EndServerLobbyPeer(std::int32_t uid);
  /**
   * Plan WP2.14: the lobby's host asks the server to launch this configuration (its Lua bytes, as
   * `LuaObject::ToByteStream` writes them). False outside a server session.
   */
  bool SendServerLaunchRequest(std::span<const std::uint8_t> configuration);
  /**
   * The lobby's host picked the map of scenario file `scenario`: the server answers whether it can play it
   * (`ERoomSignal::MapTaken`, `MapRefused`). False outside a server session.
   */
  bool SendServerMapPick(std::string_view scenario);
  /**
   * Plan WP11: the next message from the server for the game's session (`LaunchInfo`, `GameInfo`, `View`, `Beat`,
   * `CommandAnswer`, `ViewCheck`; not a lobby frame), in arrival order.
   */
  [[nodiscard]] bool TakeServerGameMessage(std::vector<std::uint8_t>& message);
  /**
   * The link to the server moves without taking anything from it (keepalives, acknowledgements): every frame while
   * the map loads, when neither the lobby nor the session's driver reads the channel. Its 10 s timeout would end it.
   */
  void KeepServerSessionAlive();
  /** Plan WP11: one message from the game's session to the server (a `Command`, `Loaded`, `Leaving`...), reliably. */
  bool SendServerGameMessage(std::span<const std::uint8_t> message);
  /** This player's uid in the server session, or 0 outside one. */
  [[nodiscard]] std::int32_t ServerSessionUid();
  /** The session's `SServerConnectRequest::playerName`: empty when the launcher gave none. */
  [[nodiscard]] std::string ServerSessionPlayerName();
  /** The channel to the server is connected or reconnecting. */
  [[nodiscard]] bool ServerSessionUp();
  /**
   * Issue #190: how long nothing has come from the server, keepalives included (they go every 250 ms on an idle
   * link), or 0 outside a session.
   */
  [[nodiscard]] std::uint64_t ServerSessionQuietUs();
  /** Issue #529: the new sessions with the server started on their own (after a lost link or a changed address). */
  [[nodiscard]] std::uint32_t ServerSessionReconnects();
  /**
   * Issue #529: the reliable messages the link took so far, and how many of them before its last lost channel (no
   * answer is coming for those that weren't answered yet).
   */
  [[nodiscard]] std::uint64_t ServerSessionReliableSends();

  /** Issue #529: the link to the server as the network panel shows it. */
  struct SServerLinkView
  {
    double rttMs = 0.0;    // smoothed round trip
    double rttMinMs = 0.0; // the lowest seen: the path with empty queues
    double lossPercent = 0.0;
    std::uint32_t reconnects = 0;
    /**
     * The round trip has stayed well over its lowest (100 ms for 5 s, until under 50 ms for 5 s): a queue on the way,
     * most often the home router's buffer filled by another download or upload on the same line.
     */
    bool queueing = false;
    double queueMs = 0.0; // the round trip over its lowest, now
  };
  /** The link's view, or none outside a connected server session. */
  [[nodiscard]] std::optional<SServerLinkView> ServerSessionLinkView();
  [[nodiscard]] std::uint64_t ServerSessionReliableSendsAtLoss();

  /**
   * Plan WP2.13, WP12.1: once a server session has its channel, the connector the lobby is made with
   * (`InternalCreateLobby`): every participant a virtual connection over that channel (ServerRelayConnector.h).
   */
  [[nodiscard]] moho::INetConnector* TakeServerLobbyConnector();

  /**
   * Plan WP2.6: the session's game has loaded its rules: what they hold goes to the server (remote/ContentCheck.h),
   * ahead of `Loaded`. `gameMods`: the launch's `GameMods` in its byte form (`LaunchInfoBase::mGameMods`).
   */
  void ReportServerContent(moho::RRuleGameRules& rules, const std::string& gameMods);
} // namespace scfa::remote
