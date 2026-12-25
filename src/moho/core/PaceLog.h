// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <chrono>
#include <string>

namespace moho
{
  /// Added in our engine implementation: called each frame on the main thread; once a minute of a match it returns
  /// the frame, sync-beat and sim-tick times (on Linux also the threads' CPU use) for the log, else an empty string.
  [[nodiscard]] std::string PACE_Frame(bool inMatch, float seconds);

  /// Counts one beat's data as taken over on the main thread while it lives.
  class CPaceBeat
  {
  public:
    CPaceBeat() = default;
    CPaceBeat(const CPaceBeat&) = delete;
    CPaceBeat& operator=(const CPaceBeat&) = delete;
    ~CPaceBeat();

  private:
    std::chrono::steady_clock::time_point mStart = std::chrono::steady_clock::now();
  };

  /// Counts one tick of the sim, on its thread.
  void PACE_SimTick(float milliseconds);
} // namespace moho
