// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "headless/SimProbe.h"

#include "headless/ReplayRunner.h"
#include "moho/console/CConFunc.h"
#include "moho/misc/SessionStartup.h"
#include "moho/misc/StartupHelpers.h"
#include "moho/sim/FafGameVersion.h"
#include "moho/sim/CWldSessionLoaderImpl.h"
#include "moho/sim/Sim.h"
#include "moho/sim/SimBeatTimes.h"
#include "moho/sim/SimBlockLane.h"
#include "moho/sim/SimDriver.h"
#include "moho/sim/WldSessionState.h"
#include "platform/PlatformDefines.h"
#include "scfa/core/utils/Logging.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <functional>
#include <map>
#include <mutex>
#include <numeric>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#if SCFA_PLATFORM_WINDOWS
#include <windows.h>
#endif

namespace
{
  // The probe's workload, as tools/simspeed/mkprobe.py's defaults: unit steps, ticks between spawning and measuring,
  // measured ticks per step, forced collections per step, the mix and how many units a tick creates.
  constexpr int kSteps[] = {500, 1500, 3000, 5000, 8000};
  constexpr int kSettle = 30;
  constexpr int kMeasure = 80;
  constexpr int kForced = 2;
  constexpr int kChunk = 500;
  constexpr int kTrim = 2;          // beats left out at each end of a step, as probe.py
  constexpr int kScoreUnits = 5000; // CPUBenchmark: the regular beat at this many probe units, in tenths of a ms
  constexpr const char* kRoot = "/scfa/maps/scfa_probe";
  constexpr const char* kStock = "/maps/scmp_028/scmp_028";

  std::atomic<bool> gRunning{false};
  std::atomic<bool> gStop{false};
  std::mutex gThreadLock;
  std::atomic<int> gStep{-1};
  std::atomic<int> gFinished{0};
  std::atomic<std::int64_t> gStartedAt{0}; // steady clock, nanoseconds
  std::mutex gOutcomeLock;
  std::string gOutcome;

  /** Ends a run: its outcome for PROBE_State, and the probe no longer running. */
  void Finish(
    const char* const outcome
  )
  {
    {
      const std::lock_guard<std::mutex> lock(gOutcomeLock);
      gOutcome = outcome;
    }
    gFinished.fetch_add(1);
    gStep.store(-1);
    gRunning.store(false);
  }

  /** The probe's thread; one still running when the process ends is stopped and waited for. */
  struct SProbeThread
  {
    std::thread thread;

    ~SProbeThread()
    {
      if (thread.joinable()) {
        gStop.store(true);
        thread.join();
      }
    }
  };

  // Stopped before the end by `gStopBackgroundSim`, which is PROBE_StopAndWait.
  SProbeThread gProbe;

  /** The engine's Lua serialization of a replay header value (VCR reads it back). */
  class LuaBytes
  {
  public:
    std::string out;

    void Number(
      const double value
    )
    {
      out.push_back('\0');
      const float f = static_cast<float>(value);
      char bytes[4];
      std::memcpy(bytes, &f, 4);
      out.append(bytes, 4);
    }
    void String(
      const std::string_view value
    )
    {
      out.push_back('\x01');
      out.append(value);
      out.push_back('\0');
    }
    void Bool(
      const bool value
    )
    {
      out.push_back('\x03');
      out.push_back(value ? '\x01' : '\x00');
    }
    void Open()
    {
      out.push_back('\x04');
    }
    void Close()
    {
      out.push_back('\x05');
    }
    void Key(
      const std::string_view key,
      const std::string_view value
    )
    {
      String(key);
      String(value);
    }
    void Key(
      const std::string_view key,
      const double value
    )
    {
      String(key);
      Number(value);
    }
    void KeyBool(
      const std::string_view key,
      const bool value
    )
    {
      String(key);
      Bool(value);
    }
  };

  void PutInt(
    std::string& out,
    const std::int32_t value
  )
  {
    char bytes[4];
    std::memcpy(bytes, &value, 4);
    out.append(bytes, 4);
  }

  void PutSized(
    std::string& out,
    const LuaBytes& value
  )
  {
    PutInt(out, static_cast<std::int32_t>(value.out.size()));
    out += value.out;
  }

  /** The ticks the script needs, as mkprobe.schedule_ticks. */
  [[nodiscard]] int ScheduleTicks()
  {
    int ticks = 5 + kMeasure + 2;
    int placed = 0;
    for (const int target : kSteps) {
      const int add = std::max(0, target - placed);
      placed = std::max(placed, target);
      ticks += add / kChunk + 2 + kSettle + kMeasure + 2;
    }
    return ticks + 40;
  }

  /** The probe replay, as tools/simspeed/mkprobe.py writes it with --root /scfa/maps/scfa_probe. */
  [[nodiscard]] std::string ProbeReplay()
  {
    std::string steps;
    for (const int s : kSteps) {
      steps += (steps.empty() ? "" : ",") + std::to_string(s);
    }
    const std::string root = kRoot;
    const std::string stock = kStock;
    LuaBytes info;
    info.Open();
    info.Key("name", "scfa sim-speed probe");
    info.Key("description", "Sim-speed probe workload: units added in steps, ordered by the map script.");
    info.Key("type", "skirmish");
    info.KeyBool("starts", true);
    info.Key("preview", "");
    info.String("size");
    info.Open();
    info.Number(1);
    info.Number(2048);
    info.Number(2);
    info.Number(2048);
    info.Close();
    info.Key("map", stock + ".scmap");
    info.Key("save", stock + "_save.lua");
    info.Key("script", root + "/scfa_probe_script.lua");
    info.Key("norushradius", 0.0);
    info.String("Configurations");
    info.Open();
    info.String("standard");
    info.Open();
    info.String("teams");
    info.Open();
    info.Number(1);
    info.Open();
    info.Key("name", "FFA");
    info.String("armies");
    info.Open();
    info.Number(1);
    info.String("ARMY_1");
    info.Number(2);
    info.String("ARMY_2");
    info.Close();
    info.Close();
    info.Close();
    info.String("customprops");
    info.Open();
    info.Close();
    info.Close();
    info.Close();
    info.String("Options");
    info.Open();
    info.Key("ScenarioFile", root + "/scfa_probe_scenario.lua");
    info.Key("Victory", "sandbox");
    info.Key("UnitCap", "1000");
    info.Key("Share", "FullShare");
    info.Key("GameSpeed", "normal");
    info.Key("FogOfWar", "explored");
    info.Key("CheatsEnabled", "false");
    info.Key("CivilianAlliance", "enemy");
    info.Key("Timeouts", "3");
    info.Key("NoRushOption", "Off");
    info.Key("PrebuiltUnits", "Off");
    info.Key("RevealCivilians", "Yes");
    info.Key("TeamSpawn", "fixed");
    info.Key("TeamLock", "locked");
    info.Key("Score", "no");
    info.Key("Unranked", "Yes");
    info.Key("ProbeSteps", steps);
    info.Key("ProbeSettle", std::to_string(kSettle));
    info.Key("ProbeMeasure", std::to_string(kMeasure));
    info.Key("ProbeForced", std::to_string(kForced));
    info.Key("ProbeMix", "60,15,25");
    info.Key("ProbeChunk", std::to_string(kChunk));
    info.Close();
    info.Close();

    std::string out = "Supreme Commander v1.50.3841";
    out.push_back('\0');
    out += "\r\n";
    out.push_back('\0');
    out += "Replay v1.9\r\n" + stock + ".scmap";
    out.push_back('\0');
    out += "\r\n\x1a";
    out.push_back('\0');
    LuaBytes mods;
    mods.Open();
    mods.Close();
    PutSized(out, mods);
    PutSized(out, info);
    out.push_back('\x01'); // one command source: its name and timeouts
    out += "Probe";
    out.push_back('\0');
    PutInt(out, 3);
    out.push_back('\0');   // cheats off
    out.push_back('\x02'); // two armies
    for (int index = 1; index <= 2; ++index) {
      LuaBytes army;
      army.Open();
      army.Key("ArmyName", "ARMY_" + std::to_string(index));
      army.Key("PlayerName", "Probe" + std::to_string(index));
      army.KeyBool("Human", true);
      army.KeyBool("Civilian", false);
      army.Key("OwnerID", "1");
      army.Key("Faction", static_cast<double>(index));
      army.Key("Team", static_cast<double>(index + 1));
      army.Key("StartSpot", static_cast<double>(index));
      army.Key("PlayerColor", static_cast<double>(index));
      army.Key("ArmyColor", static_cast<double>(index));
      army.Key("MEAN", 1500.0);
      army.Key("DEV", 500.0);
      army.Key("PL", 0.0);
      army.Key("NG", 0.0);
      army.Key("DIV", "");
      army.Key("SUBDIV", "");
      army.Key("PlayerClan", "");
      army.Close();
      PutSized(out, army);
      out.push_back('\0'); // owned by command source 0
      out.push_back('\xff');
    }
    PutInt(out, 779); // the sim's seed
    auto message = [&out](const char kind, const std::string& payload) {
      out.push_back(kind);
      const auto size = static_cast<std::uint16_t>(3 + payload.size());
      out.push_back(static_cast<char>(size & 0xff));
      out.push_back(static_cast<char>(size >> 8));
      out += payload;
    };
    message('\x01', std::string(1, '\0')); // CMDST_SetCommandSource 0
    std::string advance;
    PutInt(advance, 1);
    for (int beat = ScheduleTicks(); beat > 0; --beat) {
      message('\x00', advance); // CMDST_Advance 1
    }
    return out;
  }

  struct SStepMark
  {
    int begin = -1;
    int end = -1;
    int units = 0;
  };

  /** The script's `PROBE STEP` and `PROBE END` lines, which it logs from the probe's sim thread. */
  class ProbeLogWatch final : public scfa::LogTarget
  {
  public:
    ProbeLogWatch()
      : scfa::LogTarget(true)
    {}

    void OnMessage(
      const scfa::LogSeverity level,
      const fa::string& message,
      const fa::vector<fa::string>& context,
      const int previousDepth
    ) override
    {
      (void)level;
      (void)context;
      (void)previousDepth;
      const char* const text = std::strstr(message.c_str(), "PROBE ");
      if (text == nullptr) {
        return;
      }
      int step = 0;
      int units = 0;
      int tick = 0;
      const std::lock_guard<std::mutex> lock(mLock);
      if (std::sscanf(text, "PROBE STEP %d units=%d begin=%d", &step, &units, &tick) == 3) {
        mSteps[step].begin = tick;
        mSteps[step].units = units;
        gStep.store(step);
      } else if (std::sscanf(text, "PROBE END %d tick=%d", &step, &tick) == 2) {
        mSteps[step].end = tick;
      }
    }

    [[nodiscard]] std::map<int, SStepMark> Steps()
    {
      const std::lock_guard<std::mutex> lock(mLock);
      return mSteps;
    }

  private:
    std::mutex mLock;
    std::map<int, SStepMark> mSteps;
  };

  struct SStepResult
  {
    int step = 0;
    int units = 0;
    double meanMs = 0.0;
    double medianMs = 0.0;
    double p99Ms = 0.0;
    std::vector<std::pair<std::uint32_t, double>> regular; // beat, ms
  };

  struct SCollection
  {
    std::uint32_t beat = 0;
    double heapBytes = 0.0;
    double gcMs = 0.0;
    double dispatchMs = 0.0;
  };

  /** D_m at `units`: linear between the steps, the last segment continued (tools/simspeed Curve, without isotonic). */
  [[nodiscard]] double CurveAt(
    const std::vector<SStepResult>& steps,
    const double units
  )
  {
    if (steps.size() < 2) {
      return steps.empty() ? 0.0 : steps.front().meanMs;
    }
    std::size_t i = 1;
    while (i + 1 < steps.size() && steps[i].units < units) {
      ++i;
    }
    const SStepResult& a = steps[i - 1];
    const SStepResult& b = steps[i];
    const double span = static_cast<double>(b.units - a.units);
    const double t = span > 0.0 ? (units - a.units) / span : 0.0;
    return a.meanMs + t * (b.meanMs - a.meanMs);
  }

  void WriteCurve(
    const std::string& path,
    const std::vector<SStepResult>& steps,
    const std::vector<SCollection>& collections,
    const double c,
    const double k,
    const double seconds
  )
  {
    std::FILE* const file = std::fopen(path.c_str(), "w");
    if (file == nullptr) {
      scfa::Warnf("simprobe: cannot write %s", path.c_str());
      return;
    }
    std::fprintf(
      file, "{\"format\": 1, \"cpu\": null, \"workers\": 0, \"source\": \"game\", \"seconds\": %.2f,\n", seconds
    );
    std::fprintf(file, " \"steps\": [");
    for (std::size_t i = 0; i < steps.size(); ++i) {
      const SStepResult& s = steps[i];
      std::fprintf(
        file,
        "%s\n  {\"step\": %d, \"units\": %d, \"mean_ms\": %.4f, \"median_ms\": %.4f, \"halves\": 0, \"regular_ms\": [",
        i == 0 ? "" : ",",
        s.step,
        s.units,
        s.meanMs,
        s.medianMs
      );
      for (std::size_t j = 0; j < s.regular.size(); ++j) {
        std::fprintf(file, "%s%.4f", j == 0 ? "" : ", ", s.regular[j].second);
      }
      std::fprintf(file, "], \"regular_beats\": [");
      for (std::size_t j = 0; j < s.regular.size(); ++j) {
        std::fprintf(file, "%s%u", j == 0 ? "" : ", ", s.regular[j].first);
      }
      std::fprintf(file, "]}");
    }
    std::fprintf(file, "],\n \"collections\": [");
    for (std::size_t i = 0; i < collections.size(); ++i) {
      const SCollection& x = collections[i];
      std::fprintf(
        file,
        "%s{\"beat\": %u, \"heap\": %.0f, \"gc_ms\": %.4f, \"dispatch_ms\": %.4f}",
        i == 0 ? "" : ", ",
        x.beat,
        x.heapBytes,
        x.gcMs,
        x.dispatchMs
      );
    }
    std::fprintf(file, "],\n \"gc_fit\": {\"c\": %.6f, \"k\": %.12f}, \"repeat\": []}\n", c, k);
    std::fclose(file);
  }

  /** The steps and collections a run measured. */
  struct SProbeParts
  {
    std::vector<SStepResult> steps; // in step order from the baseline
    std::vector<SCollection> collections;
  };

  /**
   * Per step the run measured, the regular beats (no collection) inside it; every collection beat after its first
   * measured step with the heap the last load sample before it saw and its time over the step's regular mean.
   */
  [[nodiscard]] SProbeParts Measured(
    const std::map<int, SStepMark>& marks,
    const std::vector<moho::SSimLoadRecord>& records
  )
  {
    SProbeParts out;
    for (const auto& [step, mark] : marks) {
      if (mark.begin < 0 || mark.end < 0) {
        continue;
      }
      SStepResult s;
      s.step = step;
      s.units = mark.units;
      // The units the load samples inside the step saw, as probe.py takes them: the curves of both must agree.
      std::vector<std::uint32_t> sampled;
      for (const moho::SSimLoadRecord& r : records) {
        if (
          r.kind == moho::SSimLoadRecord::EKind::Load && static_cast<int>(r.beat) >= mark.begin &&
          static_cast<int>(r.beat) <= mark.end
        ) {
          sampled.push_back(r.units);
        }
      }
      if (!sampled.empty()) {
        std::sort(sampled.begin(), sampled.end());
        const std::size_t half = sampled.size() / 2;
        s.units = sampled.size() % 2 != 0 ? static_cast<int>(sampled[half])
                                          : static_cast<int>((sampled[half - 1] + sampled[half]) / 2u);
      }
      for (const moho::SSimLoadRecord& r : records) {
        const int beat = static_cast<int>(r.beat);
        if (
          r.kind == moho::SSimLoadRecord::EKind::Dispatch && r.collections == 0u && beat >= mark.begin + kTrim &&
          beat <= mark.end - kTrim
        ) {
          s.regular.emplace_back(r.beat, static_cast<double>(r.dispatchNanoseconds) / 1.0e6);
        }
      }
      if (s.regular.empty()) {
        continue;
      }
      std::vector<double> sorted;
      for (const auto& [beat, ms] : s.regular) {
        sorted.push_back(ms);
      }
      std::sort(sorted.begin(), sorted.end());
      s.meanMs = std::accumulate(sorted.begin(), sorted.end(), 0.0) / static_cast<double>(sorted.size());
      s.medianMs = sorted[sorted.size() / 2];
      s.p99Ms =
        sorted[std::min(sorted.size() - 1, static_cast<std::size_t>(0.99 * static_cast<double>(sorted.size())))];
      out.steps.push_back(std::move(s));
    }
    double heapKb = 0.0;
    for (const moho::SSimLoadRecord& r : records) {
      if (r.kind == moho::SSimLoadRecord::EKind::Load) {
        heapKb = static_cast<double>(r.luaKilobytes);
      } else if (r.kind == moho::SSimLoadRecord::EKind::Dispatch && r.collections > 0u) {
        const SStepResult* nearest = nullptr;
        for (const SStepResult& s : out.steps) {
          if (s.regular.front().first <= r.beat + kTrim) {
            nearest = &s; // the last step that began by this beat
          }
        }
        if (nearest == nullptr) {
          continue; // the map load: no step's regular beats to take it from
        }
        const double ms = static_cast<double>(r.dispatchNanoseconds) / 1.0e6;
        out.collections.push_back({r.beat, heapKb * 1024.0, std::max(0.0, ms - nearest->meanMs), ms});
      }
    }
    return out;
  }

  void ProbeMain(
    const std::string curvePath
  )
  {
#if SCFA_PLATFORM_WINDOWS
    (void)::SetThreadPriority(::GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
#endif
    const auto start = std::chrono::steady_clock::now();
    std::error_code error;
    // A name of its own, so two games on one PC don't share it.
    const std::filesystem::path replay = std::filesystem::temp_directory_path(error) /
      ("scfa_simprobe_" + std::to_string(std::hash<std::thread::id>{}(std::this_thread::get_id())) + "_" +
       std::to_string(start.time_since_epoch().count()) + ".scfareplay");
    {
      const std::string bytes = ProbeReplay();
      std::FILE* const file = std::fopen(replay.string().c_str(), "wb");
      if (file == nullptr) {
        scfa::Warnf("simprobe: cannot write %s", replay.string().c_str());
        Finish("failed");
        return;
      }
      (void)std::fwrite(bytes.data(), 1, bytes.size(), file);
      std::fclose(file);
    }
    scfa::Logf("simprobe: started (%d beats)", ScheduleTicks());

    ProbeLogWatch watch;
    moho::CWldSessionLoaderImpl loader;
    loader.mBackground = true; // the UI and the game's next session run beside it
    std::vector<moho::SSimLoadRecord> records;
    scfa::headless::SReplayOptions options;
    options.replayPath = replay.string();
    options.label = "simprobe";
    options.timeoutMinutes = 10;
    options.anyModVersion = true; // the probe's replay is written above and names no mod
    options.tearDown = true;
    options.loader = &loader;
    options.stop = &gStop;
    options.loadTraceOut = &records;
    // RunReplay sets these process-wide for a replay; the menu reads the pacing every frame and the game's sessions
    // don't set the two driver settings again: put them back.
    const int leadOnSchedule = moho::sim_LeadOnSchedule;
    const bool issueWhilePaused = moho::SIM_IssueWhilePaused();
    const moho::ESimSessionPacing pacing = moho::SIM_GetSessionPacing();
    // The game version and fixes the replay's session sets: the lobby's peer announcement reads them.
    const moho::SScfaSessionState sessionState = moho::SCFA_SaveSessionState();
    // The client's hooks for a sim and a replay reach the UI's Lua and the renderer from the thread that calls them,
    // and the probe's needs neither; no game session runs meanwhile (PROBE_Start, gStopBackgroundSim).
    const moho::ReplayLocalClientNameHook clientName = std::exchange(moho::sReplayLocalClientName, nullptr);
    const moho::SimCreatedRenderHook simCreated = std::exchange(moho::sSimCreatedRenderHook, nullptr);
#if SCFA_ARCH_64BIT
    // The sim's block free list is game state: the next game in this process must find it as its peers do, not
    // holding the probe's blocks. The probe's sim starts from an empty list; what it leaves is freed.
    std::vector<void*> freeBlocks = moho::SimBlockLane::TakeFreeBlocks();
#endif
    const scfa::headless::SReplayResult result = scfa::headless::RunReplay(options);
#if SCFA_ARCH_64BIT
    moho::SimBlockLane::SetFreeBlocks(std::move(freeBlocks));
#endif
    moho::sReplayLocalClientName = clientName;
    moho::sSimCreatedRenderHook = simCreated;
    moho::sim_LeadOnSchedule = leadOnSchedule;
    moho::SIM_SetIssueWhilePaused(issueWhilePaused);
    moho::SIM_SetSessionPacing(pacing);
    moho::SCFA_RestoreSessionState(sessionState);
    std::filesystem::remove(replay, error);
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    const bool stopped = result.stopped || gStop.load(); // a stop during the map load ends it with an error
    // A stopped run keeps nothing: a run that went on from its last step would skip ticks, and every later step would
    // see a different sim (fewer units moved and fighting), measured up to 40 % faster at 5,000 units.
    if (stopped) {
      scfa::Logf("simprobe: stopped after %.1f s", seconds);
      Finish("stopped");
      return;
    }
    if (!result.error.empty() || result.crashed) {
      scfa::Logf("simprobe: failed after %.1f s: %s", seconds, result.error.c_str());
      Finish("failed");
      return;
    }
    const SProbeParts parts = Measured(watch.Steps(), records);
    const std::vector<SStepResult>& steps = parts.steps;
    const std::vector<SCollection>& collections = parts.collections;
    double c = 0.0;
    double k = 0.0;
    if (!collections.empty()) {
      double mx = 0.0;
      double my = 0.0;
      for (const SCollection& x : collections) {
        mx += x.heapBytes;
        my += x.gcMs;
      }
      mx /= static_cast<double>(collections.size());
      my /= static_cast<double>(collections.size());
      double sxx = 0.0;
      double sxy = 0.0;
      for (const SCollection& x : collections) {
        sxx += (x.heapBytes - mx) * (x.heapBytes - mx);
        sxy += (x.heapBytes - mx) * (x.gcMs - my);
      }
      k = sxx > 0.0 ? sxy / sxx : 0.0;
      c = my - k * mx;
    }

    for (const SStepResult& s : steps) {
      scfa::Logf(
        "simprobe: step %d units %d regular %zu beats mean %.3f ms median %.3f ms",
        s.step,
        s.units,
        s.regular.size(),
        s.meanMs,
        s.medianMs
      );
    }
    if (steps.size() != std::size(kSteps) + 1) { // the script didn't run, or a step logged no end
      scfa::Logf("simprobe: failed after %.1f s: %zu steps measured", seconds, steps.size());
      Finish("failed");
      return;
    }
    const double scoreMs = CurveAt(steps, kScoreUnits);
    const int score = static_cast<int>(scoreMs * 10.0 + 0.5);
    scfa::Logf(
      "simprobe: done in %.1f s, %zu collections, G(H) = %.3f + %.3e H ms, %.3f ms at %d units: CPUBenchmark %d",
      seconds,
      collections.size(),
      c,
      k,
      scoreMs,
      kScoreUnits,
      score
    );
    if (!curvePath.empty()) {
      WriteCurve(curvePath, steps, collections, c, k, seconds);
    }
    scfa::headless::SProbeCurve curve;
    curve.build = scfa::headless::PROBE_Build();
    curve.cpu = scfa::headless::PROBE_CpuModel();
    curve.logicalCpus = static_cast<int>(std::thread::hardware_concurrency());
    curve.unixTime = static_cast<std::int64_t>(std::time(nullptr));
    curve.seconds = seconds;
    curve.gcBaseMs = c;
    curve.gcMsPerByte = k;
    for (const SStepResult& s : steps) {
      curve.steps.push_back({s.units, s.meanMs, s.medianMs, s.p99Ms});
    }
    if (moho::IUserPrefs* const prefs = moho::USER_GetPreferences(); prefs != nullptr && score > 0) {
      const std::lock_guard<std::recursive_mutex> lock(moho::USER_PreferencesLock()); // #247
      // The lobby's value (issue #779): it replaces FAF's CPU score, in the same preference and lobby message.
      prefs->SetString("SimProbeCurve", fa::string(scfa::headless::PROBE_FormatCurve(curve).c_str()));
      prefs->SetInteger("CPUBenchmark", score);
      // Played games refined the old curve; the new one starts over (headless/SimProbeLua.cpp).
      prefs->SetString("SimProbePlayed", fa::string());
    }
    Finish("done");
  }

  void StartFromConsole(
    const fa::vector<fa::string>& args
  )
  {
    const std::string path = args.size() > 1 ? std::string(args[1].c_str()) : std::string();
    if (scfa::headless::PROBE_Running()) {
      scfa::Logf("simprobe: already running");
      return;
    }
    (void)scfa::headless::PROBE_Start(path);
  }

  moho::CConFunc gCConFunc_sim_Probe(
    "sim_Probe",
    "Measures this PC's sim speed in the background (issue #779): sim_Probe [curve file]",
    &StartFromConsole
  );

  const bool sHookRegistered = (moho::gStopBackgroundSim = &scfa::headless::PROBE_StopAndWait, true);
} // namespace

bool scfa::headless::PROBE_Start(
  const std::string& curvePath
)
{
  const std::lock_guard<std::mutex> lock(gThreadLock);
  if (gRunning.load()) {
    return false;
  }
  if (moho::Sim::sInstance != nullptr) { // a game's sim: one sim at a time in the process
    scfa::Logf("simprobe: not started, a game is running");
    return false;
  }
  // A game's session from WLD_BeginSession on, or a map load of the lobby's: the two loaders share the early sim
  // inputs and the prepared sim Lua state.
  const moho::CWldSessionLoaderImpl* const gameLoader = moho::GetWldSessionLoader();
  if (
    moho::WLD_GetFrameAction() != moho::EWldFrameAction::Inactive ||
    (gameLoader != nullptr && gameLoader->mActiveLoadScenario != nullptr)
  ) {
    scfa::Logf("simprobe: not started, the game is loading a map");
    return false;
  }
  if (gProbe.thread.joinable()) {
    gProbe.thread.join();
  }
  gStop.store(false);
  gStep.store(-1);
  gStartedAt.store(std::chrono::steady_clock::now().time_since_epoch().count());
  gRunning.store(true);
  gProbe.thread = std::thread(ProbeMain, curvePath);
  return true;
}

void scfa::headless::PROBE_StopAndWait()
{
  const std::lock_guard<std::mutex> lock(gThreadLock);
  if (!gProbe.thread.joinable()) {
    return;
  }
  const bool running = gRunning.load();
  const auto asked = std::chrono::steady_clock::now();
  gStop.store(true);
  gProbe.thread.join();
  if (running) { // how long the caller (a game's start, a prefetch, the shutdown) waited for the probe
    scfa::Logf(
      "simprobe: the stop took %.0f ms",
      std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - asked).count()
    );
  }
}

bool scfa::headless::PROBE_Running()
{
  return gRunning.load();
}

scfa::headless::SProbeState scfa::headless::PROBE_State()
{
  SProbeState state;
  state.running = gRunning.load();
  state.step = gStep.load();
  state.steps = static_cast<int>(std::size(kSteps)) + 1;
  state.finished = gFinished.load();
  if (state.running) {
    const auto started = std::chrono::steady_clock::time_point(std::chrono::steady_clock::duration(gStartedAt.load()));
    state.elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
  }
  const std::lock_guard<std::mutex> lock(gOutcomeLock);
  state.outcome = gOutcome;
  return state;
}
