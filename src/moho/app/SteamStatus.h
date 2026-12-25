// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

/**
 * Added in our engine implementation (issue #560): the game known to the player's Steam client as Supreme
 * Commander: Forged Alliance (online/SteamLink.h): Steam shows them "In-Game", counts the time played, and its
 * overlay draws over the game.
 *
 * Two profile options, both on unless turned off: scfa_steam_status (the status and the time played) and
 * scfa_steam_overlay (the overlay, which needs the status, and takes effect at the next start since it has to be in
 * the process before the graphics device). `/nosteam` leaves Steam alone for one run, as do test runs
 * (SCFA_ONLINE_AUTOTEST) unless SCFA_STEAM_CLIENT_LIBRARY names a stand-in steamclient (and
 * SCFA_STEAM_OVERLAY_LIBRARY a stand-in overlay).
 */

namespace moho
{
  /** Leaves Steam alone in this process: the map editor, which runs the game's app inside it, isn't the game. */
  void STEAM_Disable();

  /** At start, after the profile is read and before the graphics device (CScApp::Init). */
  void STEAM_Start();

  /** Each frame (CScApp::Main); works once a second: the option turned on or off, Steam's messages, a retry. */
  void STEAM_Frame();

  /** At exit (CScApp::Destroy): Steam no longer shows the game. */
  void STEAM_Stop();
} // namespace moho
