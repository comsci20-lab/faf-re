// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
// Engine addition (in-game launcher plan, WP4): the launcher's launcher link side of a match (src/online/GameLink.h).

#include "online/GameLink.h"

#include <cmath>

namespace scfa::online
{
  using link::LinkArg;
  using link::LinkMessage;

  namespace
  {
    /** The game writes a tab as "/t" and a newline as "/n" (faf-netbridge Bridge.cpp GameString). */
    std::string GameString(
      std::string text
    )
    {
      for (const auto& [from, to] : {std::pair<const char*, const char*>{"/t", "\t"}, {"/n", "\n"}}) {
        std::size_t at = 0;
        while ((at = text.find(from, at)) != std::string::npos) {
          text.replace(at, 2, to);
          at += 1;
        }
      }
      return text;
    }
  } // namespace

  LinkMessage LobbyToLink(
    const JsonNode& message
  )
  {
    LinkMessage out;
    out.command = message.String("command");
    if (const JsonNode* const args = message.Get("args"); args != nullptr && args->kind == JsonNode::Kind::Array) {
      for (const JsonNode& arg : args->items) {
        if (arg.kind == JsonNode::Kind::Number) {
          out.args.push_back(LinkArg::Int(static_cast<std::int32_t>(std::llround(arg.number))));
        } else if (arg.kind == JsonNode::Kind::Bool) {
          out.args.push_back(LinkArg::Int(arg.boolean ? 1 : 0)); // launcher link has no booleans
        } else if (arg.kind == JsonNode::Kind::String) {
          out.args.push_back(LinkArg::Str(arg.text));
        } else {
          out.args.push_back(LinkArg::Str(ToJson(arg)));
        }
      }
    }
    return out;
  }

  JsonNode LinkToLobby(
    const LinkMessage& message
  )
  {
    std::vector<JsonNode> args;
    for (const LinkArg& arg : message.args) {
      args.push_back(arg.kind == LinkArg::Kind::Int ? JsonNumber(arg.number) : JsonString(GameString(arg.text)));
    }
    return JsonObject({
      {"command", JsonString(message.command)},
      {"target", JsonString("game")},
      {"args", JsonArray(std::move(args))},
    });
  }

  GameLink::GameLink()
  {
    (void)link::SocketsInit();
  }

  GameLink::~GameLink()
  {
    Stop();
  }

  void GameLink::SetLog(
    std::function<void(const char*)> log
  )
  {
    mLog = std::move(log);
  }

  void GameLink::Log(
    const std::string& line
  ) const
  {
    if (mLog) {
      mLog(("game link: " + line).c_str());
    }
  }

  std::string GameLink::GameState() const
  {
    std::lock_guard<std::mutex> lock(mLock);
    return mGameState;
  }

  std::expected<std::uint16_t, std::string> GameLink::Listen()
  {
    if (mListener == link::kInvalidSocket) {
      mListener = link::ListenTcp("127.0.0.1", 0);
      if (mListener == link::kInvalidSocket) {
        return std::unexpected(
          "no GPGNet listener on 127.0.0.1 (error " + std::to_string(link::LastSocketError()) + ")"
        );
      }
    }
    return link::LocalPort(mListener);
  }

  void GameLink::Start(
    GameLinkSettings settings,
    ToLobby toLobby
  )
  {
    mSettings = std::move(settings);
    mToLobby = std::move(toLobby);
    mStop = false;
    mThread = std::thread([this] {
      Run();
    });
  }

  void GameLink::Stop()
  {
    mStop = true;
    {
      std::lock_guard<std::mutex> lock(mLock);
      link::CloseSocket(mListener); // ends a waiting accept
      link::CloseSocket(mGame);     // ends a waiting recv
    }
    if (mThread.joinable()) {
      mThread.join();
    }
    mConnected = false;
  }

  void GameLink::Run()
  {
    // In slices, so Stop is seen on every system (link::WaitReadable).
    int ready = 0;
    while (!mStop.load() && (ready = link::WaitReadable(mListener, 200)) == 0) {}
    if (mStop.load() || ready < 0) {
      return;
    }
    const link::SocketHandle game = ::accept(mListener, nullptr, nullptr);
    link::NoSigPipe(game);
    if (game == link::kInvalidSocket) {
      if (!mStop.load()) {
        Log("the game didn't connect");
      }
      return;
    }
    {
      std::lock_guard<std::mutex> lock(mLock);
      mGame = game;
    }
    mConnected = true;
    Log("the game connected");
    link::LinkDecoder decoder;
    char buffer[16384];
    while (!mStop.load()) {
      const int waited = link::WaitReadable(game, 200);
      if (waited == 0) {
        continue;
      }
      const int got = waited < 0 ? -1 : static_cast<int>(::recv(game, buffer, sizeof(buffer), 0));
      if (got <= 0) {
        break;
      }
      decoder.Feed(buffer, static_cast<std::size_t>(got));
      bool bad = false;
      while (auto message = decoder.Next(&bad)) {
        Handle(*message);
      }
      if (bad) {
        Log("the game sent a broken GPGNet message");
        break;
      }
    }
    mConnected = false;
    {
      std::lock_guard<std::mutex> lock(mLock);
      link::CloseSocket(mGame); // no-op when Stop closed it
      mInLobby = false;
    }
    if (!mStop.load()) {
      Log("the game's GPGNet connection closed");
    }
  }

  void GameLink::Handle(
    const LinkMessage& message
  )
  {
    if (message.command == "GameState" && !message.args.empty()) {
      const std::string state = message.args[0].text;
      std::vector<LinkMessage> held;
      {
        std::lock_guard<std::mutex> lock(mLock);
        mGameState = state;
        if (state == "Lobby") {
          mInLobby = true;
          held.swap(mHeld);
        }
      }
      if (state == "Idle") {
        Write({"IceServers", {LinkArg::Str(mSettings.iceServersJson)}});
        Write(
          {"CreateLobby",
           {LinkArg::Int(mSettings.initMode),
            LinkArg::Int(0),
            LinkArg::Str(mSettings.login),
            LinkArg::Int(mSettings.playerId),
            LinkArg::Int(1)}}
        );
      }
      for (const LinkMessage& out : held) {
        Write(out);
      }
    }
    if (mToLobby) {
      mToLobby(LinkToLobby(message));
    }
  }

  void GameLink::FromLobby(
    const JsonNode& message
  )
  {
    LinkMessage out = LobbyToLink(message);
    {
      std::lock_guard<std::mutex> lock(mLock);
      if (!mInLobby) {
        mHeld.push_back(std::move(out));
        return;
      }
    }
    Write(out);
  }

  void GameLink::Write(
    const LinkMessage& message
  )
  {
    const std::string bytes = link::EncodeLink(message);
    std::lock_guard<std::mutex> lock(mLock);
    if (mGame == link::kInvalidSocket || !link::SendAll(mGame, bytes.data(), bytes.size())) {
      return;
    }
    Log("to game: " + link::DescribeLink(message));
  }
} // namespace scfa::online
