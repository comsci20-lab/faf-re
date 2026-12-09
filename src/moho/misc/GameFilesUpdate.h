// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

// Engine addition (standalone install): FAF's game files kept at FAF's latest version without FAF's client. The
// launcher downloads the files that changed into a staging folder in FAF's data folder while the game runs
// (FafGameFiles_Update, moho/app/LauncherUpdates.cpp); the next start moves them into place before anything is
// mounted, since the running game holds its .nx2 files open. A staging folder is used only once its list is written,
// so a download cut short is never applied, and an apply changes every file or none.
//
// Startup code (DISK_SetupDataAndSearchPaths) calls it, so it lives with it in every build, the server's too.

#include <filesystem>
#include <string>
#include <vector>

namespace moho
{
  /**
   * FAF's data folder an init file belongs to: the folder above its bin/, or, when that folder's gamedata leads
   * somewhere else (scfa-launch on Linux starts the game from a folder of its own with a link to FAF's gamedata; a
   * test folder on Windows may hold a junction), the folder gamedata really is in.
   */
  [[nodiscard]] std::filesystem::path GAMEFILES_DataFolder(const std::filesystem::path& initScript);

  /** The staging folder in FAF's data folder `fafData` (the folder bin/ and gamedata/ are in). */
  [[nodiscard]] std::filesystem::path GAMEFILES_StagingFolder(const std::filesystem::path& fafData);

  /** A staged update: the featured mod and game version it brings, and its files as "<group>/<name>". */
  struct GameFilesStage
  {
    std::string mod;
    int version = 0;
    std::vector<std::string> files;
  };

  /** Writes the list that makes a staging folder complete (its files must be in it already). */
  [[nodiscard]] bool GAMEFILES_WriteStage(const std::filesystem::path& fafData, const GameFilesStage& stage);

  /** The staged update in `fafData`, if a complete one is there. */
  [[nodiscard]] bool GAMEFILES_ReadStage(const std::filesystem::path& fafData, GameFilesStage& stage);

  /** What this start's apply came to: none tried, done, or refused (a file in use), with the log line. */
  struct GameFilesApply
  {
    bool tried = false;
    bool ok = false;
    std::string message;
  };

  /** How long GAMEFILES_ApplyStaged waits for a file another program holds before it refuses the update. */
  enum class GameFilesApplyWait
  {
    GameBefore, // at start-up: the game this start replaces gets up to 10 seconds to close its files
    None        // while the game runs (DISK_RemountGameData): one try, the frame doesn't stall
  };

  /**
   * With the init file the game runs on (FAF's bin/init_<mod>.lua): moves a complete staged update of that featured
   * mod into FAF's data folder and sets fa_path.lua's GameType and GameVersion. At start-up, before anything is
   * mounted; or while the game runs, from DISK_RemountGameData, which mounts the new files after it (the game's own
   * archives are open with FILE_SHARE_DELETE, so they move aside while mounted). Every file it replaces is first moved
   * aside; if one can't be (FAF's client or another game has it open), nothing changes and the update stays staged.
   * Returns what it did, for the log; empty when nothing was staged.
   */
  std::string GAMEFILES_ApplyStaged(
    const std::filesystem::path& initScript,
    GameFilesApplyWait wait = GameFilesApplyWait::GameBefore
  );

  /** This start's apply (GAMEFILES_ApplyStaged), for the launcher: a refused one isn't retried by a restart. */
  [[nodiscard]] const GameFilesApply& GAMEFILES_LastApply();
} // namespace moho
