// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace moho
{
  struct SWldSessionInfo;

  /**
   * FAF game version: the build number the FAF client stamps into ForgedAlliance.exe for each
   * release of the `faf` featured mod. `lua/version.lua` `GetVersion()` returns the same number,
   * `GetEngineVersion` reports it as "1.5.<version>", and the replay header carries it as
   * "Supreme Commander v1.50.<version>".
   *
   * FAF ships its engine fixes (FAForever/FA-Binary-Patches) as a new exe with a game release, so
   * one game version always means one set of patches. A replay plays with the patches of the
   * version that recorded it; a live or single-player game plays with those of the game data in
   * use (`/lua/version.lua`), which the FAF client gives every player of a game in the same
   * version, together with the exe of that version.
   */
  inline constexpr int kFafGameVersionOldestSupported = 3835;
  /// The newest game version whose engine patches this engine carries.
  inline constexpr int kFafGameVersionLatest = 3841;

  /**
   * Simulation behaviour that FA-Binary-Patches changed after game version 3835. Each entry is on
   * from the game version whose exe first carried it (see `FafGameVersion.cpp`).
   */
  enum class EScfaSimFix : std::uint8_t
  {
    AimLeadOncePerTick = 0,         ///< #143: no velocity lead on a target that already moved this tick (3836)
    TargetPointCollisionCentre = 1, ///< #145/#157: unit with no target bones is aimed at its collision centre (3836)
    ProjectileImpactBelowZero = 2,  ///< #154: a projectile below height 0 impacts (3840)
    RefuelUndockAboveMaxHealth = 3, ///< #169: aircraft undock when health >= max health (3840)
    ShieldRepair = 4,               ///< #175: shield repair scales with resources, and needs the shield on (3840)
    ProjectileMapEdgeCollision = 5, ///< #180: terrain extends past the map edge; replaces #154 (3841)
    /// Engine feature, not an FA-Binary-Patches one: a map's `ScenarioInfo.WaterBodies` add water levels
    /// besides its sea (.plans/water-levels/PLAN.md). In no release yet: on only by `sim_FixWaterBodies`.
    WaterBodies = 6,
    /// Engine feature, experimental: flow-field pathing (moho/path/FlowField.h). On for a session whose launch says
    /// so (`SCFA_LaunchHasFlowField`), which every player's must; `sim_FixFlowFieldPathing` forces it for tests.
    FlowFieldPathing = 7,
    /// Engine feature: a water body with a `River` (a sloped surface along a centreline, falls that block
    /// movement, docs/projects/RIVERS.md). Needs `WaterBodies`. In no release yet: on only by `sim_FixRivers`.
    /// Off, a river body with an `Elevation` is a flat lake and one without is skipped.
    WaterRivers = 8,
    Count = 9,
  };

  /// `SScfaSimFixInfo::mFirstGameVersion` of a fix no FAF release carries yet: on only by its switch.
  inline constexpr int kFafGameVersionUnreleased = 0x7FFFFFFF;

  /// Fixes active in the current session, one bit per `EScfaSimFix`; set by `SCFA_BeginSession`.
  extern std::uint32_t gScfaSessionSimFixes;

  /**
   * Whether one FA-Binary-Patches simulation fix applies to the current session. Constant for the
   * whole session, so every client and every replay run of one game takes the same branch.
   */
  [[nodiscard]] inline bool SCFA_IsSimFixActive(
    const EScfaSimFix fix
  ) noexcept
  {
    return (gScfaSessionSimFixes & (1u << static_cast<std::uint32_t>(fix))) != 0u;
  }

  /// The game version the current session runs as.
  [[nodiscard]] int SCFA_GetSessionGameVersion() noexcept;

  /**
   * Remembers the game version a replay was recorded with; the next replay session that begins
   * plays with it. Called by `VCR_SetupReplaySession` after reading the header.
   */
  void SCFA_SetReplayGameVersion(int gameVersion) noexcept;

  /**
   * Fixes the game version and the active simulation fixes for a session that is about to create
   * its sim: the recorded version for a replay, the game data's version otherwise
   * (`SCFA_GetGameDataVersion`), unless the `sim_FafGameVersion` console variable names one. The
   * `sim_Fix*` console variables can force a single fix on or off. Logs the result.
   */
  void SCFA_BeginSession(bool isReplay, std::string_view scenarioInfoText = {});

  /**
   * Engine addition (flow-field pathing): the key in a launch's `ScenarioInfo.Options` that says the game plays with
   * flow-field pathing. Stamped by the launch (`SCFA_StampLaunchOptions`), so the replay header carries it too.
   */
  inline constexpr const char* kScfaFlowFieldOption = "FafFlowFieldPathing";

  /// Whether this build has flow-field pathing at all (the `SCFA_FLOWFIELD_PATHING` build option).
  [[nodiscard]] constexpr bool SCFA_FlowFieldBuilt() noexcept
  {
#if defined(SCFA_FLOWFIELD_PATHING) && SCFA_FLOWFIELD_PATHING
    return true;
#else
    return false;
#endif
  }

  /// The player's switch `path_FlowField`: whether the next game this client sets up plays with flow fields.
  [[nodiscard]] bool SCFA_FlowFieldWanted() noexcept;

  /**
   * Whether this session's flow-field pathing was forced by `sim_FixFlowFieldPathing` (tests, headless replays) rather
   * than taken from the game's launch. Only then do the feature's measuring switches (`path_FlowFieldMode`,
   * `path_FlowFieldMinGroup`, `path_AssistSpread`) apply: a game played by people runs the defaults, which the launch
   * does not carry, so one player changing them cannot put the game out of step.
   */
  [[nodiscard]] bool SCFA_FlowFieldTestSwitches() noexcept;

  /**
   * Whether the serialized `ScenarioInfo` of a launch (`LaunchInfoBase::mScenarioInfo`) says flow-field pathing:
   * `Options.FafFlowFieldPathing` is true. Reads the text without a Lua state.
   */
  [[nodiscard]] bool SCFA_LaunchHasFlowField(std::string_view scenarioInfoText) noexcept;

  /// The serialized `ScenarioInfo` of a session's launch, for `SCFA_BeginSession`; empty when it has none.
  [[nodiscard]] std::string_view SCFA_SessionScenarioText(const SWldSessionInfo& sessionInfo) noexcept;

  /**
   * The game version of the mounted game data: `Version` in `/lua/version.lua`, as FAF's
   * `GetVersion()` returns it. `kFafGameVersionOldestSupported` when the file is missing or has
   * no version (the original game's data, which has none of FAF's later patches).
   */
  [[nodiscard]] int SCFA_GetGameDataVersion();

  /**
   * Reads `local Version = "3839"` (either quote) out of the text of FAF's `lua/version.lua`;
   * 0 when there is no such line.
   */
  [[nodiscard]] int SCFA_ParseLuaVersionFile(std::string_view text) noexcept;

  /**
   * Reads the game version out of a replay header string ("Supreme Commander v1.50.3840"); 0 when
   * the string has another form.
   */
  [[nodiscard]] int SCFA_ParseReplayGameVersion(std::string_view header) noexcept;

  /**
   * Engine addition (issue #535): whether a replay name is a live stream, a game watched while it is played
   * (`gpgnet://<host>/<path>`, the scheme's case ignored), rather than a file.
   */
  [[nodiscard]] bool SCFA_IsLiveReplayStream(std::string_view name) noexcept;

  /**
   * Engine addition (issue #535): why a live stream recorded on FAF game version `streamVersion` can't be watched on
   * game data of version `dataVersion` (`SCFA_GetGameDataVersion`). The watcher simulates the game on its own data, so
   * other data goes out of step at the first checksum. Empty when the versions are the same.
   */
  [[nodiscard]] std::string SCFA_LiveStreamDataMismatch(int streamVersion, int dataVersion);
} // namespace moho
