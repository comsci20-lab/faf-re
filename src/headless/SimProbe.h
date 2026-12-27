// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <string>

// Added in our engine implementation (issue #779): the sim-speed probe inside the game. It plays the probe replay
// (data/scfa/maps/scfa_probe, the workload tools/simspeed/mkprobe.py writes for headless) on a thread of its own, with
// no world session and no window, the way headless plays a replay, while the menu or the lobby keeps running. It
// loads the map with a session loader of its own, which shares process-wide load state with the game's loader, so the
// two never load at once: it doesn't start while a session or a map load of the game's runs, and a game that starts
// or a map the lobby prefetches stops it first (`gStopBackgroundSim`), as does the app's shutdown.
//
// The result is this PC's curve: the mean dispatch time of the regular beats at each unit step and a line through the
// collections' times over the Lua heap. It goes to the log (`simprobe:` lines), to the curve file when one is named
// (the format tools/simspeed/probe.py writes, which predict.py reads), and to two preferences: `SimProbeCurve`, the
// whole curve as text (PROBE_FormatCurve), and `CPUBenchmark`, the regular beat at 5,000 probe units in tenths of a
// ms, which the lobby sends to the other players. Steps and collections are measured as probe.py measures them
// (headless/SimProbeMeasure.h). The probe takes at most kSimProbeLimitSeconds: a PC that needs longer gets a curve of
// the steps it passed by then. A step that another program disturbed is measured again when a second run of the whole
// workload still fits.

#include <cstdint>
#include <vector>

namespace scfa::headless
{
  // The dispatching thread also runs chunks. Let the pool cap the remaining CPUs at its own limit.
  // The probe owns the sim until it exits, including cancellation and the optional second pass.
  class SProbeWorkers
  {
  public:
    SProbeWorkers(
      int& setting,
      unsigned int cpus
    )
      : mSetting(setting)
      , mPrevious(setting)
    {
      mSetting = cpus > 1u ? static_cast<int>(cpus - 1u) : 0;
    }

    ~SProbeWorkers()
    {
      mSetting = mPrevious;
    }

    SProbeWorkers(const SProbeWorkers&) = delete;
    SProbeWorkers& operator=(const SProbeWorkers&) = delete;

  private:
    int& mSetting;
    int mPrevious;
  };

  /** One measured step of a probe curve. */
  struct SProbeCurveStep
  {
    int units = 0;
    double meanMs = 0.0;   // mean regular dispatch time
    double medianMs = 0.0; // median regular dispatch time
    double p99Ms = 0.0;    // 99th percentile of the regular dispatch times
  };

  /** A PC's probe curve and what it was measured on. */
  struct SProbeCurve
  {
    std::string build;   // PROBE_Build() of the build that measured it
    std::string cpu;     // PROBE_CpuModel()
    int logicalCpus = 0; // std::thread::hardware_concurrency()
    std::int64_t unixTime = 0;
    double seconds = 0.0;  // how long the probe took
    double gcBaseMs = 0.0; // a collection's time G(H) = gcBaseMs + gcMsPerByte * H
    double gcMsPerByte = 0.0;
    std::vector<SProbeCurveStep> steps;
  };

  /** The text `SimProbeCurve` holds: "1|build|cpu|cpus|unix time|seconds|gc base|gc per
   * byte|units:mean:median:p99;...". */
  [[nodiscard]] std::string PROBE_FormatCurve(const SProbeCurve& curve);

  /** Reads PROBE_FormatCurve's text; false when it isn't one (another version, a damaged preference). */
  [[nodiscard]] bool PROBE_ParseCurve(const std::string& text, SProbeCurve& out);

  /** The build a curve belongs to: the commit and the architecture. */
  [[nodiscard]] std::string PROBE_Build();

  /** This PC's CPU model as the CPU reports it, or "" where it can't be read. */
  [[nodiscard]] std::string PROBE_CpuModel();

  /** Whether a stored curve should be measured again here: another build, CPU or CPU count, or older than 30 days. */
  [[nodiscard]] bool PROBE_CurveStale(const SProbeCurve& curve, std::int64_t nowUnix);

  /** What the probe does now, for the UI. */
  struct SProbeState
  {
    bool running = false;
    int step = -1;        // the step it measures, from 0 (the baseline), or -1 while it loads
    int steps = 0;        // steps in a run, baseline included
    double elapsed = 0.0; // seconds since it started, while it runs
    int finished = 0;     // runs that ended in this process, whatever their outcome
    std::string outcome;  // the last run's: "done", "stopped", "failed", or "" before the first
  };

  [[nodiscard]] SProbeState PROBE_State();

  /**
   * Starts the probe on its own thread; false when one runs already, or a game's session or map load is under way.
   * `curvePath`: where to write the curve file, or "".
   */
  bool PROBE_Start(const std::string& curvePath);

  /** Asks a running probe to stop at its next beat and waits until its thread has ended. */
  void PROBE_StopAndWait();

  /** Whether a probe runs now. */
  [[nodiscard]] bool PROBE_Running();
} // namespace scfa::headless
