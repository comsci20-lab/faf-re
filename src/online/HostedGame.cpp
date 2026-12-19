// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "online/HostedGame.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>

#include "online/ControlService.h"
#include "online/Json.h"

// Added in our engine implementation: see HostedGame.h.

namespace scfa::online
{
  namespace
  {
    constexpr std::int32_t kFirstOpenUid = 1001; // as tools/cmd/server-host numbers open seats
    constexpr std::uint32_t kFactions = 4;       // UEF, Aeon, Cybran, Seraphim: Faction 1..4

    [[nodiscard]] std::string RandomHex(
      const std::size_t bytes
    )
    {
      std::random_device source; // the system's random source (Windows: rand_s; libc++: /dev/urandom)
      static constexpr char kDigits[] = "0123456789abcdef";
      std::string out;
      out.reserve(bytes * 2u);
      for (std::size_t i = 0; i < bytes; ++i) {
        const auto byte = static_cast<unsigned>(source() & 0xFFu);
        out.push_back(kDigits[byte >> 4u]);
        out.push_back(kDigits[byte & 0xFu]);
      }
      return out;
    }

    /** A Lua string literal: single quotes, with backslashes, quotes and control characters escaped. */
    [[nodiscard]] std::string LuaString(
      const std::string& text
    )
    {
      std::string out = "'";
      for (const char c : text) {
        if (c == '\\' || c == '\'') {
          out.push_back('\\');
          out.push_back(c);
        } else if (static_cast<unsigned char>(c) < 0x20u) {
          char escaped[8];
          std::snprintf(escaped, sizeof(escaped), "\\%03u", static_cast<unsigned>(static_cast<unsigned char>(c)));
          out += escaped;
        } else {
          out.push_back(c);
        }
      }
      out.push_back('\'');
      return out;
    }
  } // namespace

  std::string PublicAddress(
    const HostedGameSpec& spec
  )
  {
    return spec.publicHost + ":" + std::to_string(spec.port);
  }

  std::vector<HostedSeat> MakeHostedSeats(
    const HostedGameSpec& spec
  )
  {
    std::vector<HostedSeat> seats;
    const int count = std::clamp(spec.seats, 2, 16);
    std::int32_t next = kFirstOpenUid;
    for (int seat = 1; seat <= count; ++seat) {
      HostedSeat made;
      made.seat = seat;
      if (seat == 1) {
        made.uid = spec.hostUid;
      } else {
        if (next == spec.hostUid) {
          ++next;
        }
        made.uid = next++;
      }
      made.token = RandomHex(24);
      seats.push_back(std::move(made));
    }
    return seats;
  }

  std::string HostedMatchFile(
    const HostedGameSpec& spec,
    const std::vector<HostedSeat>& seats,
    const std::uint32_t seed
  )
  {
    std::string b;
    b += "-- Written by the game for a server game its player hosts (" + spec.name + ").\n";
    b += "MatchSeed = " + std::to_string(1u + seed % (1u << 30u)) + "\n";
    // The host's lobby.lua runs the lobby with a host's powers (options, ejects), as in an ordinary game.
    b += "MatchLobbyControl = 'player'\n";
    b += "MatchRules = { MinPlayers = 2 }\n";
    b += "MatchTokens = {";
    for (const HostedSeat& seat : seats) {
      b += " ['" + std::to_string(seat.uid) + "'] = " + LuaString(seat.token) + ",";
    }
    b += " }\nMatchConfig = {\n  GameMods = {},\n  Observers = {},\n  GameOptions = {\n";
    b += "    ScenarioFile = " + LuaString(spec.scenarioFile) +
      ",\n    TeamLock = 'locked',\n    AllowObservers = true,\n";
    b += "  },\n  PlayerOptions = {\n";
    // Each seat's faction is drawn here, as tools/cmd/server-host draws a random one: a player-hosted lobby takes the
    // host's game options at launch but keeps the seats as written (ServerMain's TakeHostOptions), and the sim can't
    // create a commander for Faction 5 ("random"), so every army was defeated at the first beat.
    std::mt19937 factions(seed);
    for (const HostedSeat& seat : seats) {
      // An open seat is named as tools/cmd/server-host names one ("Player <seat>"): FAF's lobby.lua ejects a player
      // whose name is shorter than 2 characters (AddPlayer's Accept), and the joining player's lobby takes this name.
      const std::string name = seat.seat == 1 ? spec.hostName : "Player " + std::to_string(seat.seat);
      b += "    [" + std::to_string(seat.seat) + "] = {\n      PlayerName = " + LuaString(name) +
        ", Human = true, OwnerID = '" + std::to_string(seat.uid) + "', Ready = false, Civilian = false,\n";
      b += "      Faction = " + std::to_string(1u + factions() % kFactions) +
        ", Team = 1, StartSpot = " + std::to_string(seat.seat) + ", MEAN = 1500, DEV = 500, PL = 1000,\n";
      b +=
        "      NG = 0, DIV = '', Country = '', Clan = '', BadMap = false, PlayerColor = " + std::to_string(seat.seat) +
        ", ArmyColor = " + std::to_string(seat.seat) + ",\n    },\n";
    }
    b += "  },\n}\n";
    return b;
  }

  std::string HostedJoinLine(
    const std::string& address,
    const HostedSeat& seat
  )
  {
    return "/connectserver " + address + " /servertoken " + seat.token + " /serveruid " + std::to_string(seat.uid);
  }

  std::vector<std::string> HostedServerArgs(
    const HostedGameSpec& spec,
    const std::string& matchPath
  )
  {
    const std::filesystem::path out = std::filesystem::path(spec.folder) / "out";
    std::vector<std::string> args{
      "--match",
      matchPath,
      "--out",
      out.string(),
      "--listen",
      "0.0.0.0:" + std::to_string(spec.port),
      "--lobby-seconds",
      std::to_string(std::max(1, spec.lobbyMinutes) * 60),
    };
    if (!spec.saveFolder.empty()) {
      args.push_back("--restore-folder");
      args.push_back(spec.saveFolder);
    }
    args.insert(args.end(), spec.engineArgs.begin(), spec.engineArgs.end());
    return args;
  }

  std::expected<std::unique_ptr<HostedGame>, std::string> HostedGame::Start(
    const HostedGameSpec& spec,
    ControlServiceClient* const control
  )
  {
    if (spec.serverProgram.empty() || !std::filesystem::exists(spec.serverProgram)) {
      return std::unexpected("no server program at " + spec.serverProgram);
    }
    if (spec.scenarioFile.empty() || spec.hostUid <= 0 || spec.port == 0u) {
      return std::unexpected(std::string("a hosted game needs a map, the player's FAF id and a port"));
    }
    std::error_code error;
    std::filesystem::create_directories(std::filesystem::path(spec.folder) / "out", error);
    if (error) {
      return std::unexpected("can't make " + spec.folder + ": " + error.message());
    }
    std::unique_ptr<HostedGame> game(new HostedGame());
    game->mSpec = spec;
    game->mControl = control;
    game->mSeats = MakeHostedSeats(spec);
    const std::string matchPath = (std::filesystem::path(spec.folder) / "match.lua").string();
    {
      std::ofstream file(matchPath, std::ios::binary | std::ios::trunc);
      file << HostedMatchFile(spec, game->mSeats, static_cast<std::uint32_t>(std::random_device{}()));
      if (!file) {
        return std::unexpected("unwritable: " + matchPath);
      }
    }
    auto server = platform::process::Child::Spawn(
      spec.serverProgram,
      HostedServerArgs(spec, matchPath),
      std::filesystem::path(spec.serverProgram).parent_path().string(),
      game->LogFile()
    );
    if (!server) {
      return std::unexpected(server.error());
    }
    game->mServer = std::move(*server);
    game->mHostJoin = HostedJoinLine("127.0.0.1:" + std::to_string(spec.port), game->mSeats.front());
    const std::string publicAddress = PublicAddress(spec);
    for (std::size_t i = 1; i < game->mSeats.size(); ++i) {
      game->mOpenLines.push_back(HostedJoinLine(publicAddress, game->mSeats[i]));
    }
    game->SetStatus("the server starts on port " + std::to_string(spec.port));
    if (control != nullptr) {
      game->mThread = std::thread([raw = game.get()] {
        raw->Heartbeats();
      });
    }
    return game;
  }

  HostedGame::~HostedGame()
  {
    Stop();
  }

  std::string HostedGame::ListingId() const
  {
    std::lock_guard<std::mutex> lock(mLock);
    return mListingId;
  }

  bool HostedGame::Running()
  {
    std::lock_guard<std::mutex> lock(mServerLock);
    return mServer && mServer->Running();
  }

  bool HostedGame::LobbyOpen()
  {
    // Read at most 4 times a second: the launcher asks every frame while the server loads.
    const auto now = std::chrono::steady_clock::now();
    if (!mLobbyOpen && now - mLogReadAt >= std::chrono::milliseconds(250)) {
      mLogReadAt = now;
      // The server says "Lobby open for <n> s, hosted by uid <uid>" once its port takes players (ServerMain.cpp).
      std::ifstream log(LogFile(), std::ios::binary);
      for (std::string line; !mLobbyOpen && std::getline(log, line);) {
        mLobbyOpen = line.find("Lobby open for") != std::string::npos;
      }
    }
    return mLobbyOpen;
  }

  std::string HostedGame::LogFile() const
  {
    return (std::filesystem::path(mSpec.folder) / "server.out").string();
  }

  std::string HostedGame::Status() const
  {
    std::lock_guard<std::mutex> lock(mLock);
    return mStatus;
  }

  void HostedGame::SetStatus(
    std::string text
  )
  {
    std::lock_guard<std::mutex> lock(mLock);
    mStatus = std::move(text);
  }

  void HostedGame::Heartbeats()
  {
    int beatSeconds = 15;
    while (!mStop.load()) {
      if (!Running()) {
        int code = -1;
        {
          std::lock_guard<std::mutex> lock(mServerLock);
          code = mServer ? mServer->ExitCode() : -1;
        }
        SetStatus("the server ended (exit code " + std::to_string(code) + ")");
        break;
      }
      PlayerGame listing;
      listing.id = ListingId();
      listing.name = mSpec.name;
      listing.map = mSpec.mapId;
      listing.address = PublicAddress(mSpec);
      listing.region = mSpec.region;
      listing.version = mSpec.version;
      listing.maxPlayers = static_cast<int>(mSeats.size());
      listing.state = mPlaying.load() ? "playing" : "lobby";
      listing.seats = mOpenLines;
      listing.code = mSpec.code;
      {
        std::lock_guard<std::mutex> lock(mLock);
        listing.players = 1 + mClaimed;
      }
      const auto answer = mControl->ListPlayerGame(listing);
      if (!answer) {
        SetStatus("not listed: " + answer.error());
      } else {
        int claimed = 0;
        if (const JsonNode* const claims = answer->Get("claims"); claims != nullptr) {
          claimed = static_cast<int>(claims->members.size());
        }
        std::string id;
        if (const JsonNode* const game = answer->Get("game"); game != nullptr) {
          id = game->String("id");
        }
        beatSeconds = std::clamp(static_cast<int>(answer->Number("heartbeat_seconds", 15.0)), 2, 60);
        {
          std::lock_guard<std::mutex> lock(mLock);
          if (!id.empty()) {
            mListingId = id;
          }
          mClaimed = claimed;
          mStatus = "listed on the master server, " + std::to_string(claimed) + " of " +
            std::to_string(mOpenLines.size()) + " open seats taken";
        }
      }
      // A lobby fills faster than a heartbeat: renew more often while it waits for players.
      const int wait = mPlaying.load() ? beatSeconds : std::min(beatSeconds, 5);
      for (int i = 0; i < wait * 10 && !mStop.load(); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
      }
    }
    if (const std::string id = ListingId(); !id.empty()) {
      (void)mControl->UnlistPlayerGame(id);
      std::lock_guard<std::mutex> lock(mLock);
      mListingId.clear();
    }
  }

  void HostedGame::Stop()
  {
    mStop.store(true);
    if (mThread.joinable()) {
      mThread.join();
    }
    std::lock_guard<std::mutex> lock(mServerLock);
    if (mServer) {
      mServer->Stop(std::chrono::milliseconds(3000));
    }
  }
} // namespace scfa::online
