// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

// Engine addition (in-game launcher plan, WP3): our control service (docs/CONTROL_SERVICE.md) as the launcher sees it:
// the lobbies on our dedicated servers, live from GET /api/v1/events (Server-Sent Events), and a player's request for a
// game they host (POST /api/v1/requests), signed in with the player's FAF access token (accept_access_tokens).

#include <atomic>
#include <expected>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "online/Json.h"
#include "platform/Http.h"

namespace scfa::online
{
  /** One seat of a lobby ("A lobby as its viewer sees it"). */
  struct ServerSeat
  {
    int seat = 0;
    std::string kind; ///< human or ai
    std::string name;
    std::string uid; ///< the FAF id's digits; empty for an open seat (the service sends no id for one, or `open`)
    std::string ai;
  };

  /** One lobby on one of our servers. */
  struct ServerRoom
  {
    std::string key; ///< <host>/<id>
    std::string host;
    std::string name;
    std::string state; ///< starting, lobby, game, ended, failed, stopped
    std::string kind;
    std::string origin; ///< organised, hosted, host
    std::string tournament;
    std::string map;
    std::vector<ServerSeat> seats;
    /**
     * The download each player needs, KB/s (`min_connection_kbps`, the server's MatchRules.MinConnectionKBps);
     * 0 when none was given.
     */
    int minConnectionKBps = 0;
    bool stale = false;
    /** The viewer's own join line (`you.join`) or watch line (`you.watch`), when the lobby has a seat for them. */
    std::string join;
    std::string watch;
  };

  /**
   * Engine addition: one of the service's game hosts, as a player sees it (`hosts` of the stream's snapshot, then each
   * `host` event; docs/CONTROL_SERVICE.md, GET /api/v1/hosts).
   */
  struct ServerHost
  {
    std::string name;
    std::string region;
    bool reachable = false;     ///< the service reached it on its last check
    int lobbies = 0;            ///< running
    bool playerHosting = false; ///< takes games players ask for
  };

  /** A game the signed-in player hosts on one of our servers (POST /api/v1/requests). */
  struct ServerGameRequest
  {
    std::string map;
    /** Seats after the player's own: each "human" (open) or an AI's name ("rush", ...). */
    std::vector<std::string> otherSeats;
    std::map<std::string, std::string> options;
    std::string host;   ///< empty: the service picks
    std::string region; ///< empty: any
    bool byPing = false;
  };

  /**
   * Engine addition (docs/CLIENT_SERVER.md "The master server"): a server game a player's own game hosts, as the
   * service lists it (GET /api/v1/games), and as the hosting game lists it (POST, PUT /api/v1/games).
   */
  struct PlayerGame
  {
    std::string id; ///< the service's; empty in a listing not made yet
    std::string name;
    std::string map;
    std::string address; ///< host:port the players' games connect to
    std::string region;
    std::string version;
    int players = 0;
    int maxPlayers = 0;
    bool password = false;
    int openSeats = 0;
    std::string state; ///< "lobby" or "playing"
    int hostUid = 0;
    std::string hostName;
    /** Listing only: the free seats' join lines and the join code (never in what the service lists). */
    std::vector<std::string> seats;
    std::string code;
  };

  class ControlServiceClient
  {
  public:
    enum class State
    {
      Stopped,
      Connecting,
      Live,
      Failed,
      /**
       * Engine addition: a quiet service (SetQuietUntilLive) that hasn't answered yet: the player isn't shown it,
       * and it is tried again every 60 s.
       */
      Unavailable,
    };
    using TokenSource = std::function<std::expected<std::string, std::string>()>;

    /** `baseUrl`: the service's address, e.g. https://control.example.org (no trailing slash). */
    ControlServiceClient(std::string baseUrl, std::string userAgent);
    ~ControlServiceClient();
    ControlServiceClient(const ControlServiceClient&) = delete;
    ControlServiceClient& operator=(const ControlServiceClient&) = delete;

    void SetLog(std::function<void(const char*)> log);
    /** Where the player's FAF access token comes from, for the stream and for requests. */
    void SetTokens(TokenSource tokens);
    /**
     * Engine addition: a service the build names itself, which a player may not reach (it may serve one network
     * only): until its stream has opened once, a failure leaves it Unavailable instead of Failed. Before Start.
     */
    void SetQuietUntilLive(
      bool quiet
    ) noexcept
    {
      mQuietUntilLive = quiet;
    }
    /** Follows the service's event stream on a thread of its own, reconnecting after 5 s when it drops. */
    void Start();
    void Stop();

    [[nodiscard]] State GetState() const noexcept
    {
      return mState.load();
    }
    /** The service's address as given. */
    [[nodiscard]] const std::string& Address() const noexcept
    {
      return mBaseUrl;
    }
    [[nodiscard]] std::string Message() const;
    [[nodiscard]] std::vector<ServerRoom> Lobbies() const;
    /** Engine addition: the service's game hosts by name, as its stream last told them; empty before it opened. */
    [[nodiscard]] std::vector<ServerHost> Hosts() const;
    /** Asks for a game the player hosts; the service's answer (`request`, `ref`, `placement`) or why not. */
    [[nodiscard]] std::expected<JsonNode, std::string> RequestGame(const ServerGameRequest& request);
    /**
     * Engine addition: one of the player's requests as its host has it now (GET /api/v1/requests/<ref>, `ref` being
     * <host>/<id>): the service's answer (`request` with `state`, `position`, `reason`, `lobby`) or why not.
     */
    [[nodiscard]] std::expected<JsonNode, std::string> FollowRequest(const std::string& ref);
    /** Engine addition: the player's requests (GET /api/v1/requests): the service's answer (`requests`) or why not. */
    [[nodiscard]] std::expected<JsonNode, std::string> PlayerRequests();
    /** Engine addition: cancels one (DELETE /api/v1/requests/<ref>): out of the queue, or its lobby stopped. */
    [[nodiscard]] std::expected<JsonNode, std::string> CancelRequest(const std::string& ref);

    /** Engine addition: the player-hosted games, as the stream last told them; empty before it opened. */
    [[nodiscard]] std::vector<PlayerGame> PlayerGames() const;
    /**
     * Engine addition: lists the game this player's game hosts (`game.id` empty: a new listing, else its heartbeat);
     * the service's answer (`game` with its `id`, `claims`, `heartbeat_seconds`) or why not.
     */
    [[nodiscard]] std::expected<JsonNode, std::string> ListPlayerGame(const PlayerGame& game);
    /** Engine addition: takes the listing off (DELETE /api/v1/games/<id>). */
    [[nodiscard]] std::expected<JsonNode, std::string> UnlistPlayerGame(const std::string& id);
    /** Engine addition: one free seat of a listed game for this player: the answer's `join` line, or why not. */
    [[nodiscard]] std::expected<std::string, std::string> ClaimSeat(const std::string& id, const std::string& code);
    /**
     * Engine addition (#352): one open seat of a player's own lobby on our servers (`key` <host>/<id>) for this player
     * (POST /api/v1/lobbies/<key>/claim): the answer's `join` line, or why not.
     */
    [[nodiscard]] std::expected<std::string, std::string> ClaimLobbySeat(const std::string& key);

  private:
    /** One call of the API with the player's token: the answer when it says `ok`, else why not. */
    [[nodiscard]] std::expected<JsonNode, std::string>
    Call(const char* method, const std::string& path, const std::string& body);
    void Run();
    void Event(const std::string& name, const std::string& data);
    void Log(const std::string& line) const;
    void SetMessage(std::string text);

    std::string mBaseUrl;
    std::string mUserAgent;
    TokenSource mTokens;
    std::function<void(const char*)> mLog;
    platform::http::Stream mStream;
    std::thread mThread;
    std::atomic<State> mState{State::Stopped};
    std::atomic<bool> mStop{false};
    bool mQuietUntilLive = false;
    bool mEverLive = false; // the Run thread's own
    mutable std::mutex mLock;
    std::string mMessage;
    std::map<std::string, ServerRoom> mLobbies;
    std::map<std::string, ServerHost> mHosts;
    std::map<std::string, PlayerGame> mGames;
  };

  /** One lobby object as the service sends it. */
  [[nodiscard]] ServerRoom ReadServerLobby(const JsonNode& node);
  /** Engine addition: one host object as the service sends it. */
  [[nodiscard]] ServerHost ReadServerHost(const JsonNode& node);
  /** Engine addition: one player-hosted game object as the service sends it. */
  [[nodiscard]] PlayerGame ReadPlayerGame(const JsonNode& node);
} // namespace scfa::online
