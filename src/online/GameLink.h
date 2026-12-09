// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

// Engine addition (in-game launcher plan, WP4): the launcher's launcher link side of one FAF match, as
// docs/LAUNCHER_NATIVE_NETWORK.md asks of a launcher with no ICE adapter. A listener on 127.0.0.1 the game connects
// to (its /gpgnet); on the game's GameState Idle, IceServers then CreateLobby (tools/seat native.go, faf-netbridge
// Bridge::HandleGame); the lobby's messages for the game held until the game's GameState Lobby, as FAF's adapter
// holds them; every game message passed to the lobby as {"command", "target": "game", "args"}.

#include <atomic>
#include <cstdint>
#include <expected>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "online/link/LinkWire.h"
#include "online/link/LinkSocket.h"
#include "online/Json.h"

namespace scfa::online
{
  struct GameLinkSettings
  {
    std::string login;
    std::int32_t playerId = 0;
    /** CreateLobby's first argument: 1 for matchmaker games, else 0. */
    int initMode = 0;
    /** IceServers' text: the API's ICE session object or a list of {urls, username, credential}. */
    std::string iceServersJson = "[]";
  };

  class GameLink
  {
  public:
    using ToLobby = std::function<void(const JsonNode& message)>;

    GameLink();
    ~GameLink();
    GameLink(const GameLink&) = delete;
    GameLink& operator=(const GameLink&) = delete;

    void SetLog(std::function<void(const char*)> log);
    /** Opens the listener on 127.0.0.1; its port, for the game's /gpgnet 127.0.0.1:<port>. */
    [[nodiscard]] std::expected<std::uint16_t, std::string> Listen();
    /** Waits for the game on a thread of its own; its messages go to `toLobby`. */
    void Start(GameLinkSettings settings, ToLobby toLobby);
    /** A lobby message for the game ("target": "game"): sent once the game's lobby is up, held until then. */
    void FromLobby(const JsonNode& message);
    void Stop();

    [[nodiscard]] bool Connected() const noexcept
    {
      return mConnected.load();
    }
    [[nodiscard]] std::string GameState() const;

  private:
    void Run();
    void Handle(const link::LinkMessage& message);
    void Write(const link::LinkMessage& message);
    void Log(const std::string& line) const;

    GameLinkSettings mSettings;
    ToLobby mToLobby;
    std::function<void(const char*)> mLog;
    link::SocketHandle mListener = link::kInvalidSocket;
    link::SocketHandle mGame = link::kInvalidSocket;
    std::thread mThread;
    std::atomic<bool> mStop{false};
    std::atomic<bool> mConnected{false};
    mutable std::mutex mLock; ///< mGame's sends, the state, the held messages
    std::string mGameState;
    bool mInLobby = false;
    std::vector<link::LinkMessage> mHeld;
  };

  /** A lobby message for the game as launcher link: its args' numbers as ints, the rest as strings. */
  [[nodiscard]] link::LinkMessage LobbyToLink(const JsonNode& message);
  /** A game's launcher link message as the lobby takes it, the game's "/t" and "/n" as a tab and a newline (the
   * adapter's). */
  [[nodiscard]] JsonNode LinkToLobby(const link::LinkMessage& message);
} // namespace scfa::online
