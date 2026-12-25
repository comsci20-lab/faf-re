// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include "moho/core/PaceLog.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <numeric>
#include <vector>

#include "platform/PlatformDefines.h"

#if SCFA_PLATFORM_LINUX // the kernel counts how long each thread ran and waited
#include <fstream>
#include <optional>
#include <utility>

#include "platform/posix/SystemPosix.h"
#endif

namespace moho
{
  namespace
  {
    constexpr float kSecondsPerLine = 60.0f;

    // The main thread's; the sim's ticks are behind the mutex.
    std::vector<float> sFrames;
    std::vector<float> sBeats;
    double sSeconds = 0;

    std::atomic<bool> sRecording{false};
    std::mutex sTicksMutex;
    std::vector<float> sTicks;

    /// Times in milliseconds. The caller clears the samples after this report.
    [[nodiscard]] std::string Summary(
      std::vector<float>& times
    )
    {
      if (times.empty()) {
        return "none";
      }
      const auto percentile = times.begin() + (times.size() * 95 - 1) / 100;
      std::nth_element(times.begin(), percentile, times.end());
      const float average = std::accumulate(times.begin(), times.end(), 0.0f) / static_cast<float>(times.size());
      char text[96];
      std::snprintf(
        text,
        sizeof(text),
        "%zu, mean %.1f ms, p95 %.1f ms, max %.1f ms",
        times.size(),
        average,
        *percentile,
        *std::max_element(percentile, times.end())
      );
      return text;
    }

#if SCFA_PLATFORM_LINUX // see above
    struct SThreadTime
    {
      double mRan = 0.0;    // seconds
      double mWaited = 0.0; // seconds
    };

    std::array<unsigned, 64> sFramesOnCpu{};
    std::atomic<std::uint32_t> sSimThread{0};
    std::uint32_t sMeasuredSimThread = 0;
    std::optional<SThreadTime> sMainTime;
    std::optional<SThreadTime> sSimTime;

    [[nodiscard]] std::optional<SThreadTime> TimeOf(
      const std::uint32_t thread
    )
    {
      std::ifstream file("/proc/self/task/" + std::to_string(thread) + "/schedstat");
      double ran = 0.0;
      double waited = 0.0;
      if (!(file >> ran >> waited)) {
        return {};
      }
      return SThreadTime{ran * 1e-9, waited * 1e-9};
    }

    /// What `thread` did since `last`, which takes its times now.
    [[nodiscard]] std::string Since(
      std::optional<SThreadTime>& last,
      const std::uint32_t thread
    )
    {
      const auto before = std::exchange(last, TimeOf(thread));
      if (!before || !last || last->mRan < before->mRan || last->mWaited < before->mWaited) {
        return "unavailable";
      }
      char text[64];
      std::snprintf(
        text,
        sizeof(text),
        "%.0f %% running and %.0f %% waiting for a CPU",
        100.0 * (last->mRan - before->mRan) / sSeconds,
        100.0 * (last->mWaited - before->mWaited) / sSeconds
      );
      return text;
    }

    [[nodiscard]] std::string Threads()
    {
      std::string text = "; main thread " + Since(sMainTime, platform::posix::CurrentThreadId());
      if (sMeasuredSimThread != 0) {
        text += ", sim thread " + Since(sSimTime, sMeasuredSimThread);
      }
      text += "; frames by CPU";
      for (std::size_t cpu = 0; cpu < sFramesOnCpu.size(); ++cpu) {
        if (sFramesOnCpu[cpu] != 0) {
          text += " " + std::to_string(cpu) + ":" + std::to_string(100 * sFramesOnCpu[cpu] / sFrames.size()) + " %";
        }
      }
      return text;
    }
#endif
  } // namespace

  std::string PACE_Frame(
    const bool inMatch,
    const float seconds
  )
  {
    if (inMatch != sRecording.load(std::memory_order_relaxed)) {
      // Start a fresh interval even if the previous match ended exactly on a report.
      sFrames.clear();
      sBeats.clear();
      sSeconds = 0;
#if SCFA_PLATFORM_LINUX // see above
      sFramesOnCpu = {};
      sMeasuredSimThread = 0;
      if (inMatch) {
        sMainTime = TimeOf(platform::posix::CurrentThreadId());
      }
#endif
      const std::lock_guard<std::mutex> lock(sTicksMutex);
      sTicks.clear();
#if SCFA_PLATFORM_LINUX // see above
      sSimThread.store(0, std::memory_order_relaxed);
#endif
      sRecording.store(inMatch, std::memory_order_relaxed);
    }
    if (!inMatch || !(seconds > 0) || !std::isfinite(seconds)) {
      return {};
    }
    sFrames.push_back(seconds * 1000.0f);
    sSeconds += seconds;
#if SCFA_PLATFORM_LINUX // read scheduler counters only on the main thread
    const auto cpu = platform::posix::CurrentProcessorNumber();
    if (cpu < sFramesOnCpu.size()) {
      ++sFramesOnCpu[cpu];
    }
    const auto simThread = sSimThread.load(std::memory_order_relaxed);
    if (simThread != sMeasuredSimThread) {
      sMeasuredSimThread = simThread;
      sSimTime = TimeOf(simThread);
    }
#endif
    if (sSeconds < kSecondsPerLine) {
      return {};
    }

    std::vector<float> ticks;
    {
      const std::lock_guard<std::mutex> lock(sTicksMutex);
      ticks.swap(sTicks);
    }
    std::string line =
      "frames " + Summary(sFrames) + "; sync beats " + Summary(sBeats) + "; sim ticks " + Summary(ticks);
#if SCFA_PLATFORM_LINUX // see above
    line += Threads();
    sFramesOnCpu = {};
#endif
    sFrames.clear();
    sBeats.clear();
    sSeconds = 0.0f;
    return line;
  }

  CPaceBeat::~CPaceBeat()
  {
    if (sRecording.load(std::memory_order_relaxed)) {
      sBeats.push_back(std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - mStart).count());
    }
  }

  void PACE_SimTick(
    const float milliseconds
  )
  {
    if (!sRecording.load(std::memory_order_relaxed)) {
      return; // a headless replay or server never draws a frame
    }
    const std::lock_guard<std::mutex> lock(sTicksMutex);
    if (!sRecording.load(std::memory_order_relaxed)) {
      return;
    }
    sTicks.push_back(milliseconds);
#if SCFA_PLATFORM_LINUX // see above
    static thread_local const auto thread = platform::posix::CurrentThreadId();
    sSimThread.store(thread, std::memory_order_relaxed);
#endif
  }
} // namespace moho
