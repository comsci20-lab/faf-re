// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "Timer.h"
using namespace scfa;

LARGE_INTEGER sPerformanceFrequency;
float sTimerCycleToSeconds;
volatile LONGLONG cycle;

/**
 * Caches QueryPerformanceFrequency and precomputes cycle-to-seconds scale.
 */
BOOL InitializePerformanceFrequencyCache()
{
  const BOOL result = QueryPerformanceFrequency(&sPerformanceFrequency);
  sTimerCycleToSeconds = 1.0f / static_cast<float>(sPerformanceFrequency.QuadPart);
  return result;
}

inline void EnsurePerformanceFrequencyInitialized()
{
  if (!sPerformanceFrequency.QuadPart) {
    (void)InitializePerformanceFrequencyCache();
  }
}

/**
 * Captures the current monotonic cycle counter as the timer baseline.
 */
time::Timer::Timer()
  : mTime{GetCycle()}
{}

/**
 * Replaces the timer baseline with the current monotonic cycle counter.
 */
void time::Timer::Reset()
{
  this->mTime = GetCycle();
}

/**
 * Returns elapsed cycle count since last stored timestamp and updates the timer baseline.
 */
LONGLONG time::Timer::ElapsedCyclesAndReset()
{
  const LONGLONG curTime = GetCycle();
  const LONGLONG diff = curTime - this->mTime;
  this->mTime = curTime;
  return diff;
}

/**
 * Returns elapsed cycle count since the timer baseline without mutating state.
 */
LONGLONG time::Timer::ElapsedCycles() const
{
  return GetCycle() - this->mTime;
}

/**
 * Converts elapsed cycle delta to microseconds.
 */
LONGLONG time::Timer::ElapsedMicroseconds() const
{
  return CyclesToMicroseconds(this->ElapsedCycles());
}

/**
 * Converts elapsed cycle delta to seconds.
 */
float time::Timer::ElapsedSeconds() const
{
  return CyclesToSeconds(this->ElapsedCycles());
}

/**
 * Returns elapsed wall-clock time in milliseconds since the timer baseline.
 */
float time::Timer::ElapsedMilliseconds() const
{
  return CyclesToMilliseconds(this->ElapsedCycles());
}

/**
 * Returns a monotonic process cycle value derived from
 * `QueryPerformanceCounter`, clamped to never move backward.
 */
LONGLONG time::GetCycle()
{
  LARGE_INTEGER PerformanceCount;
  QueryPerformanceCounter(&PerformanceCount);
  while (true) {
    const LONGLONG current = cycle;
    LONGLONG next = PerformanceCount.QuadPart;
    if (next < current) {
      next = current + 1;
      PerformanceCount.QuadPart = next;
    }

    const LONGLONG observed = InterlockedCompareExchange64(&cycle, next, current);
    if (observed == current) {
      return PerformanceCount.QuadPart;
    }
  }
}

/**
 * Converts performance-counter cycles to microseconds using cached frequency.
 */
LONGLONG time::CyclesToMicroseconds(
  const LONGLONG cycles
)
{
  EnsurePerformanceFrequencyInitialized();
  const LONGLONG freq = sPerformanceFrequency.QuadPart;
  const LONGLONG seconds = cycles / freq;
  const LONGLONG remainder = cycles % freq;
  return (seconds * 1000000LL) + ((remainder * 1000000LL) / freq);
}

/**
 * Converts performance-counter cycles to milliseconds.
 */
float time::CyclesToMilliseconds(
  const LONGLONG cycles
)
{
  EnsurePerformanceFrequencyInitialized();
  return static_cast<float>(cycles) * sTimerCycleToSeconds * 1000.0f;
}

/**
 * Converts performance-counter cycles to seconds.
 */
float time::CyclesToSeconds(
  const LONGLONG cycles
)
{
  EnsurePerformanceFrequencyInitialized();
  return static_cast<float>(cycles) * sTimerCycleToSeconds;
}

/**
 * Returns the process-wide system timer, captured on first use. The timer is a *function-local* static.
 */
time::Timer const& time::GetSystemTimer()
{
  static const Timer systemTimer;
  return systemTimer;
}

LONGLONG time::MicrosecondsToCycles(
  const LONGLONG micro
)
{
  EnsurePerformanceFrequencyInitialized();
  const LONGLONG freq = sPerformanceFrequency.QuadPart;
  const LONGLONG seconds = micro / 1000000LL;
  const LONGLONG remainder = micro % 1000000LL;
  return (seconds * freq) + ((remainder * freq) / 1000000LL);
}

/**
 * Converts milliseconds to performance-counter cycles.
 */
LONGLONG time::MillisecondsToCycles(
  const float milli
)
{
  EnsurePerformanceFrequencyInitialized();
  return static_cast<LONGLONG>(sPerformanceFrequency.QuadPart * milli * 0.001);
}

/**
 * Converts seconds to performance-counter cycles.
 */
LONGLONG time::SecondsToCycles(
  const float sec
)
{
  EnsurePerformanceFrequencyInitialized();
  return static_cast<LONGLONG>(sPerformanceFrequency.QuadPart * sec);
}
