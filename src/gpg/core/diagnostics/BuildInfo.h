// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

namespace gpg::diag
{
  /**
   * Engine addition (issue #215): the git commit this executable was built from, read
   * by the scfa_build_info build step (cmake/ScfaBuildInfo.cmake). Each value is
   * "unknown" when the build had no git checkout.
   */

  /// Full commit hash.
  [[nodiscard]] const char* BuildCommit() noexcept;

  /// First 7 characters of the commit hash, with "-dirty" when tracked files had
  /// local edits, e.g. "a48d131-dirty".
  [[nodiscard]] const char* BuildCommitShort() noexcept;

  /// `git describe --tags --dirty` output, e.g. "v1.1.1-186-ga48d131-dirty".
  [[nodiscard]] const char* BuildDescribe() noexcept;

  /// Target architecture: "x64", "x86" or "x64-linux".
  [[nodiscard]] const char* BuildArch() noexcept;

  /// Whether tracked files had local edits.
  [[nodiscard]] bool BuildDirty() noexcept;

  /// The line shown to players: "scfa-re, Draiget & contributors, build 2026.11.001 x64" on a
  /// release or nightly, "... build 2026.11.001-a48d131-dirty x64" on anything else (the lobby
  /// label and the first line of the network-stats panel).
  [[nodiscard]] const char* BuildLabel() noexcept;

  /// The build's name as the label shows it: the release or nightly tag ("2026.11.001",
  /// "2026.11.002-nightly") for a clean build of a tagged commit; for any other build the newest
  /// such number in its history and the short commit ("2026.11.002-a48d131", "-dirty" after it
  /// for local edits), or the short commit alone when it has no such tag.
  [[nodiscard]] const char* BuildVersion() noexcept;

  /// Compilation date of the build metadata, e.g. "Nov 10 2026".
  [[nodiscard]] const char* BuildDate() noexcept;

  /// The FAF game versions this build's replay parity checks play, comma-separated and ascending
  /// ("3835,3840"): one per corpus in tools/parity-data/corpus (cmake/ScfaBuildInfo.cmake). Empty
  /// for a build from a checkout without tools/.
  [[nodiscard]] const char* BuildTestedGameVersions() noexcept;

  /// One line for logs and reports: "a48d131-dirty x64 Release (master, v1.1.1-186-ga48d131-dirty)".
  [[nodiscard]] const char* BuildIdentity() noexcept;
} // namespace gpg::diag
