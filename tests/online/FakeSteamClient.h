// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// A stand-in for the Steam client's steamclient library (issue #560, online::SteamLink): the same exports
// (CreateInterface "SteamClient020", Steam_BGetCallback, Steam_FreeLastCallback) and one more, FakeSteam_Control,
// that hands the tests what it saw and what it should answer.

#include <cstdint>

struct FakeSteamControl
{
  // What it answers.
  bool refusePipe = false; ///< CreateSteamPipe gives 0 (no Steam)
  bool noUser = false;     ///< ConnectToGlobalUser gives 0 (no account signed in)
  bool owned = true;       ///< BIsSubscribedApp
  int queued[128] = {};    ///< callbacks waiting, by id
  std::uint8_t queuedFirstByte[128] = {};
  int queuedCount = 0;

  // What it saw.
  int pipesCreated = 0;
  int pipesOpen = 0;
  int usersConnected = 0;
  int usersReleased = 0;
  int shutdownChecks = 0; ///< BShutdownIfAllPipesClosed
  int callbacksTaken = 0;
  int callbacksFreed = 0;
  bool takenWithoutFree = false; ///< Steam_BGetCallback again before Steam_FreeLastCallback
  std::uint32_t askedApp = 0;
  char appIdAtPipe[32] = {};  ///< SteamAppId when the pipe was made
  char gameIdAtPipe[32] = {}; ///< SteamGameId when the pipe was made
};

using FakeSteamControlFn = FakeSteamControl* (*)();
