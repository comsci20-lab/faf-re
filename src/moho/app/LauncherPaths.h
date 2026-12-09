// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

// Engine addition (in-game launcher, issue #522): paths for the launcher. Text in the engine, in Lua and in
// platform::process is UTF-8, while std::filesystem reads a char string in the system's code page on Windows, and
// throws for a name that has none there; so the launcher's paths become text, and text a path, only here. Then
// FAF's client's data folders, where the launcher finds its replays and game files.

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace moho
{
  /** A path from UTF-8 text; bytes that aren't UTF-8 don't throw. */
  [[nodiscard]] std::filesystem::path PathFromUtf8(std::string_view text);
  /** A path as UTF-8 text; a name no text has doesn't throw. */
  [[nodiscard]] std::string PathToUtf8(const std::filesystem::path& path);
  /** A path an environment variable holds; empty when it isn't set. */
  [[nodiscard]] std::filesystem::path PathFromEnv(const char* name);

  /**
   * One of the engine's own folders (USER_GetReplayDir()) as std::filesystem takes it, without a separator at its
   * end. The engine writes those paths with backslashes on every system; on POSIX only the Win32 file calls read them
   * so, and a '\' is a letter of a name to std::filesystem.
   */
  [[nodiscard]] std::filesystem::path NativeFolder(const std::string& engineFolder);

  /**
   * FAF's client's data folders (replays, gamedata, bin below them), each once: those whose bin folder one of the init
   * files is in (ONLINE_InitFiles), and the client's default, %ProgramData%\FAForever on Windows and ~/.faforever
   * elsewhere. On POSIX also the ones the init files' gamedata links into: scfa-launch starts the game with an init
   * file in a folder of its own.
   */
  [[nodiscard]] std::vector<std::filesystem::path> FafDataFolders(const std::vector<std::filesystem::path>& initFiles);
} // namespace moho
