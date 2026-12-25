// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation (issue #321): a tray icon for the game's own peer links (native mode #274).
// FAF's ICE adapter had one; with no adapter the game shows it. The tooltip counts links up, relayed and lost; the
// menu lists the peers and can show the network panel (#322), reconnect a peer, open the log folder and copy
// diagnostics for a bug report. The icon runs on its own thread with its own window, so it works while the game
// window is minimised out of fullscreen. It also shows the launcher's notices as Windows notifications while
// another app is in front, starting the icon for that if no link has. Switch: net_TrayIcon (default 1). Windows
// only; elsewhere these do nothing, but for the log on Android, where the log folder is the system's share sheet
// (NETDIAG_OpenLogFolder, NETDIAG_LogFilePath, and ScfaLogs_Share for the UI Lua).

#include <string>

namespace moho
{
  extern bool net_TrayIcon;

  // Shared by the tray menu and the network panel (#322). `owner` is a window of the calling thread (an HWND): the
  // clipboard needs one. Windows only.
  [[nodiscard]] std::string NETDIAG_OpenLogFolder(void* owner);
  [[nodiscard]] std::string NETDIAG_LogFilePath(); // the game's /log file, empty without one
  [[nodiscard]] std::string NETDIAG_Text();        // the build, every link, the log file, the network log lines
  [[nodiscard]] bool NETDIAG_CopyText(void* owner, const std::string& text);

  // Shows the icon from now until NETTRAY_Stop or the end of the process.
  // Idempotent. Any thread.
  void NETTRAY_Start();

  // Forward launcher notices only while another application has focus.
  void NETTRAY_LauncherNotice(const std::string& title, const std::string& text);

  // Removes the icon. Any thread but the icon's own.
  void NETTRAY_Stop();
} // namespace moho
