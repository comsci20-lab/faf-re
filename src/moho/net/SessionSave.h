// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <array>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace gpg
{
  class Stream;
}

namespace moho
{
  class CClientManagerImpl;
  class CNetClient;
  class ISTIDriver;
  class CSimDriver;
  class CWldSession;
  struct SSavedGameHeader;
  struct SWldSessionInfo;
  struct SSimKeyframeHeader;

  /**
   * Engine addition, not in the binary (multiplayer saves, issue #575): the players of a multiplayer game save it
   * together. A player asks, every active player (connected, with an army still in the game) has to agree, and every
   * player then saves the same beat into their own save folder. The vote travels as peer feature traffic
   * (`EPeerFeature::SessionSave`, kinds 9 to 12 of `CLIMSG_PeerFeatures`), never in the command stream, so the sim and
   * the replay don't change. docs/MULTIPLAYER_SAVES.md.
   *
   * Payloads, after the kind byte (little-endian):
   * - `SaveVoteAsk`: u32 vote, u8 initiator client, u8 voter count, that many u8 client indices.
   * - `SaveVoteAnswer`: u32 vote, u8 1 yes / 0 no.
   * - `SaveCommit`: u32 vote, i32 dispatch beat to save at, 16-byte save id, i64 unix time.
   * - `SaveVoteEnd`: u32 vote, u8 `ESaveVoteEnd`.
   */

  /// Why a vote ended without a save. Sent as a byte, so values never change.
  enum class ESaveVoteEnd : std::uint8_t
  {
    Refused = 0,
    TimedOut = 1,
    VoterLeft = 2,
    AskerLeft = 3,
    /// The asking player's game couldn't name a beat.
    Failed = 4,
  };

  /// Seconds a vote waits for every answer.
  inline constexpr int kSaveVoteSeconds = 30;
  /// Seconds before the same player can ask again after a vote they asked for.
  inline constexpr int kSaveVoteCooldownSeconds = 20;
  /// Beats past the last one the asking player has issued: no player can have run them when the commit arrives, and
  /// each player's main frame has this long to hand the save to its driver.
  inline constexpr int kSaveCommitLeadBeats = 30;

  /// One player of a multiplayer save, as its file lists them.
  struct SMultiplayerSavePlayer
  {
    std::string name;
    std::int32_t ownerId{0};      // FAF player id, 0 when unknown
    std::int32_t army{-1};        // army index (0-based), -1 for none
    std::int32_t sourceIndex{-1}; // command source index in the launch
    bool connected{true};         // connected when the game was saved
  };

  /// What a multiplayer save file says about itself, readable without unpacking the game.
  struct SMultiplayerSaveInfo
  {
    std::array<std::uint8_t, 16> saveId{};
    std::uint32_t dispatchBeat{0};
    std::uint32_t simBeat{0};
    std::uint32_t gameTick{0};
    std::array<std::uint8_t, 16> checksum{}; ///< the newest checksum the sim computed (every sim_ChecksumPeriod beats)
    std::uint32_t checksumBeat{0};           ///< the beat `checksum` is of
    std::string build;
    std::int64_t unixTime{0};
    std::string map;
    std::string sessionName;
    /// The player whose copy this is: players on one machine share one save folder.
    std::string localPlayer;
    std::vector<SMultiplayerSavePlayer> players;
  };

  /// The file name extension of multiplayer saves.
  inline constexpr const char* kMultiplayerSaveExtension = ".scfamp";

  class LaunchInfoBase;

  /// One army of the running game, as the vote reads it.
  struct SSessionSaveArmy
  {
    bool outOfGame{false};
    std::vector<std::uint32_t> sources; // the command sources that may control it
  };

  /**
   * What the save vote reads of the running game. The client fills it from its world (SessionStartup.cpp), headless's
   * live player from its own session (headless/LiveLockstep.cpp); neither is linked by the other.
   */
  struct SSessionSaveWorld
  {
    CSimDriver* driver{nullptr};
    CClientManagerImpl* manager{nullptr};
    const LaunchInfoBase* launch{nullptr};
    /// By army index. Empty: every connected client with a command source counts as active.
    std::vector<SSessionSaveArmy> armies;
    std::string map;
    /// The launch settings a restore starts from (`SSavedGameHeader`).
    std::function<bool(SSavedGameHeader&)> header;
  };

  /// Fills the running game's `SSessionSaveWorld`; false when there is none. Set by whoever runs games.
  inline bool (*gSessionSaveWorld)(SSessionSaveWorld& out) = nullptr;

  /// The folder saves go to when none is given; without it, `savegames` beside the working folder.
  inline std::string (*gSessionSaveFolder)() = nullptr;

  /// Called on the main thread once a save is written: true and the file's path, or false and why it failed.
  using SaveDoneFn = std::function<void(bool ok, const std::string& pathOrWhy)>;

  /**
   * Writes a .scfamp of the running game once exactly `dispatchBeat` beats have run
   * (`CSimDriver::RequestSaveGameAtBeat`): `info` (save id, unix time, players, map, local player; the beats, checksum
   * and build are filled in), `launch` (the launch settings a restore starts from: `SESSION_BuildSavedGameHeader` in a
   * client) and the exact sim save. Into `folder`, or the save folder when it's empty. False with `why` when it can't
   * even start; `done` reports the rest. Main thread. The vote (#575) and a server's own saves (#196) both use it.
   */
  [[nodiscard]] bool SESSIONSAVE_RequestSave(
    CSimDriver& driver,
    const SSavedGameHeader& launch,
    SMultiplayerSaveInfo info,
    std::int32_t dispatchBeat,
    std::string folder,
    SaveDoneFn done,
    std::string* why = nullptr
  );

  /**
   * As `SESSIONSAVE_RequestSave`, but with `when` set the save is taken before the first dispatch it says yes to
   * (`CSimDriver::RequestSaveGameWhen`; asked on the sim thread under the driver's lock) and `dispatchBeat` is ignored.
   * Save and rehost (#580) saves this way at the beat where the game leaves the dropped players.
   */
  [[nodiscard]] bool SESSIONSAVE_RequestSaveWhen(
    CSimDriver& driver,
    const SSavedGameHeader& launch,
    SMultiplayerSaveInfo info,
    std::int32_t dispatchBeat,
    std::function<bool(std::int32_t dispatchBeat)> when,
    std::string folder,
    SaveDoneFn done,
    std::string* why = nullptr
  );

  /// Reads a multiplayer save's own header. False for any other file.
  [[nodiscard]] bool SESSIONSAVE_ReadInfo(const std::string& path, SMultiplayerSaveInfo& out);

  /// A peer's save vote message, under the client manager's lock (`CPeerFeatures::Receive`).
  void
  SESSIONSAVE_HandlePeerMessage(CClientManagerImpl& manager, CNetClient& peer, const char* payload, std::size_t size);

  /// Once a frame on the main thread, with the session's driver: timeouts, the commit, handing saves to the driver.
  void SESSIONSAVE_MainFrame(ISTIDriver& driver);

  /**
   * The launch a save keeps: a restored game's own launch is a `LaunchInfoLoad`, whose `mSharedLaunchInfo` holds the
   * lobby's `LaunchInfoNew` (set by `SESSIONSAVE_PrepareRestore`), so saving a restored game again keeps that.
   */
  [[nodiscard]] std::shared_ptr<LaunchInfoBase> SESSIONSAVE_LaunchToKeep(const std::shared_ptr<LaunchInfoBase>& launch);

  /// The game ended: forgets the vote.
  void SESSIONSAVE_Reset();

  /**
   * Unpacks a multiplayer save's game: `game` is a scratch file positioned at the sim archive, `keyframe` its header,
   * as a replay keyframe is (`SIM_BeginKeyframeRestore`, `LaunchInfoLoad::mReadArchive`). Headless `--resume-from`
   * takes a save this way. False with `why` for any other file.
   */
  [[nodiscard]] bool SESSIONSAVE_OpenGame(
    const std::string& path,
    std::shared_ptr<std::FILE>& game,
    SSimKeyframeHeader& keyframe,
    std::string& why
  );

  /**
   * Issue #576: when this client chose a save for its next game (`ScfaSave_Arm`), the session starts from it instead of
   * a new game: checks the build and that every saved player sits in their saved seat, then hands the sim the saved
   * game as rejoin does. Throws when the save can't be used, so the game doesn't quietly start fresh while the other
   * players restore.
   */
  void SESSIONSAVE_PrepareRestore(SWldSessionInfo& sessionInfo);

  /**
   * `SESSIONSAVE_PrepareRestore` for a dedicated server (issue #577): false with the reason in `why` instead of
   * stopping the process, so the server refuses to host (a wrong player in a saved seat, another build's save).
   */
  [[nodiscard]] bool SESSIONSAVE_TryPrepareRestore(SWldSessionInfo& sessionInfo, std::string& why);

  /**
   * The stream this game records its replay to, made from `sink` (issue #608). A new game gets the replay header; a
   * game that starts from a multiplayer save gets the saved game's replay so far instead (its header and every command
   * up to the saved beat), so its replay plays from the start of the game; nullptr when that save has none, and the
   * game isn't recorded. With `canBeSaved` (a multiplayer game, a game server) or rejoin on, the recording keeps a
   * copy in memory (`REJOIN_WrapRecording`) that a multiplayer save takes. Call it before `SESSIONSAVE_PrepareRestore`
   * or after it, for the same session.
   */
  [[nodiscard]] std::unique_ptr<gpg::Stream>
  SESSIONSAVE_BeginRecording(std::unique_ptr<gpg::Stream> sink, const SWldSessionInfo& sessionInfo, bool canBeSaved);

  /**
   * The saved command-source number for each command source of a restore's lobby launch, in launch order (issue #580).
   * Each saved player is found by name, or by the name now in their seat (`replacements`: saved name -> new name).
   * Sources the save doesn't have get numbers after the saved ones. `emptySaved` gets the saved numbers of players
   * who weren't connected at the save and aren't in the lobby: their seats stay empty and their armies idle. Throws
   * when a player who was connected at the save isn't in the lobby.
   */
  [[nodiscard]] std::vector<std::uint32_t> SESSIONSAVE_SavedSourceNumbers(
    const std::vector<SMultiplayerSavePlayer>& players,
    const std::vector<std::string>& lobbySources,
    const std::vector<std::pair<std::string, std::string>>& replacements,
    std::vector<std::uint32_t>& emptySaved
  );

  /**
   * True when `SESSIONSAVE_PrepareRestore` will start this session from a save (one chosen, or `/restoresave`). Such a
   * session isn't recorded: its replay would start a new game from the lobby's launch and play the restored game's
   * orders into it.
   */
  [[nodiscard]] bool SESSIONSAVE_WillRestore(const SWldSessionInfo& sessionInfo);

  /**
   * The launch settings a save keeps for a game run without a world session (headless, the server): the launch, the
   * map and the scenario text, no focus army.
   */
  [[nodiscard]] SSavedGameHeader
  SESSIONSAVE_LaunchHeader(const std::shared_ptr<LaunchInfoBase>& launch, const std::string& map);

  /**
   * Chooses `path` for the next game's start, as `ScfaSave_Arm` does: `replacements` maps a saved player's name to the
   * name now in that seat. False with `why` for a file that isn't a multiplayer save of this build.
   */
  [[nodiscard]] bool SESSIONSAVE_Arm(
    const std::string& path,
    std::vector<std::pair<std::string, std::string>> replacements,
    std::string& why
  );

  /// Issue #577: in a game on a server, the server holds the only sim, runs the vote and saves. A player's game sends
  /// its ask and answer through these (set by the server-mode driver while it runs) and shows the vote the server
  /// reports with `SESSIONSAVE_SetRemoteVote`, through the same `ScfaSave_*` calls a lockstep game's panel uses.
  inline bool (*gSessionSaveRemoteAsk)() = nullptr;
  inline bool (*gSessionSaveRemoteAnswer)(bool yes) = nullptr;

  struct SRemoteSaveVoter
  {
    std::string name;
    std::string answer; ///< waiting, yes, no
    bool isLocal{false};
  };

  /// The server's vote, as the save panel reads it (`ScfaSave_State`).
  struct SRemoteSaveVote
  {
    std::uint32_t id{0};
    std::string phase{"idle"}; ///< idle, voting, saving, saved, failed
    std::string text;
    std::string path; ///< the save's file name on the server, once saved
    std::string asker;
    bool askerIsLocal{false};
    double secondsLeft{0.0};
    std::vector<SRemoteSaveVoter> voters;
  };

  /// The server's newest word on the vote. Any thread.
  void SESSIONSAVE_SetRemoteVote(SRemoteSaveVote vote);
  /// The server-mode game ended: the next game starts with no vote.
  void SESSIONSAVE_ClearRemoteVote();

  /// The multiplayer save with id `idHex` (32 hex digits) in `folder`, or empty when there is none there.
  [[nodiscard]] std::string SESSIONSAVE_FindSave(const std::string& folder, const std::string& idHex);

  /// Issue #577: as `SESSIONSAVE_Arm`, for a game server starting its host's save from the host's lobby: every saved
  /// seat goes to whoever the lobby put in it (the host's lobby checked who may take which seat).
  [[nodiscard]] bool SESSIONSAVE_ArmAsSeated(const std::string& path, std::string& why);

  /// Kinds of `LOBMSG_PeerFeatures` (first payload byte) that pass a save file to a lobby player who hasn't got it.
  /// SaveWant {id[16], u64 offset}; SaveChunk {id[16], u64 offset, u64 total, bytes}; SaveNone {id[16]}.
  inline constexpr std::uint8_t kLobbySaveWant = 3;
  inline constexpr std::uint8_t kLobbySaveChunk = 4;
  inline constexpr std::uint8_t kLobbySaveNone = 5;

  /// Sends one `LOBMSG_PeerFeatures` payload to lobby player `uid`; false when there is no lobby or no link to them.
  /// Set by the lobby (`CMatchLobbyPeerFeatures`) while one exists.
  inline bool (*gSessionSaveLobbySend)(std::int32_t uid, const char* payload, std::size_t size) = nullptr;

  /// A lobby player's save-transfer message (kinds above). Main thread.
  void SESSIONSAVE_LobbyReceive(std::int32_t peerUid, const char* payload, std::size_t size);

  /// The lobby is gone: drops the file being sent and fails a fetch that is still running.
  void SESSIONSAVE_LobbyClosed();

  /// Asks lobby player `hostUid` for their copy of the save `idHex` (32 hex digits); it lands in the save folder.
  /// True when asked (or already asking); false with `why`. Main thread.
  [[nodiscard]] bool SESSIONSAVE_StartFetch(std::int32_t hostUid, const std::string& idHex, std::string& why);

  struct SSaveFetchState
  {
    std::string phase; ///< idle, fetching, done, failed
    std::string id;
    std::uint64_t received{0};
    std::uint64_t total{0};
    std::string path; ///< where the received file is, once done
    std::string text; ///< why it failed
  };

  [[nodiscard]] SSaveFetchState SESSIONSAVE_FetchState();
} // namespace moho
