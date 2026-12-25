// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// A map environment's settings brought into range and laid over one another. Every program builds this, the
// simulating ones for their Lua calls: it holds no sine, cosine or power, which those may not take from the host.
#include "moho/render/environment/EnvironmentModel.h"

#include <algorithm>
#include <cmath>

namespace moho::environment
{
  namespace
  {
    [[nodiscard]] float Finite(
      const float value,
      const float otherwise
    ) noexcept
    {
      return std::isfinite(value) ? value : otherwise;
    }

    void TidyColour(
      float rgb[3],
      const float otherwise
    ) noexcept
    {
      for (int k = 0; k < 3; ++k) {
        rgb[k] = std::clamp(Finite(rgb[k], otherwise), 0.0f, 4.0f);
      }
    }
  } // namespace

  float WrapHour(
    const float hour
  ) noexcept
  {
    const float wrapped = std::fmod(Finite(hour, 12.0f), 24.0f);
    return wrapped < 0.0f ? wrapped + 24.0f : wrapped;
  }

  void Tidy(
    Spec& spec
  ) noexcept
  {
    spec.cycle = spec.cycle != 0U ? 1U : 0U;
    spec.hour = WrapHour(spec.hour);
    spec.dayMinutes = std::clamp(Finite(spec.dayMinutes, 30.0f), 2.0f, 1440.0f);
    spec.dayShare = std::clamp(Finite(spec.dayShare, 0.65f), 0.3f, 0.9f);
    spec.nightLight = std::clamp(Finite(spec.nightLight, 0.5f), 0.2f, 1.0f);
    TidyColour(spec.nightColour, 1.0f);
    TidyColour(spec.duskColour, 1.0f);

    spec.weather = static_cast<Weather>(std::min<std::uint8_t>(static_cast<std::uint8_t>(spec.weather), 3U));
    spec.weatherAmount = std::clamp(Finite(spec.weatherAmount, 1.0f), 0.1f, 3.0f);
    spec.weatherRamp = std::clamp(Finite(spec.weatherRamp, 60.0f), 0.0f, 3600.0f);
    spec.loopMinutes = std::clamp(Finite(spec.loopMinutes, 0.0f), 0.0f, 1440.0f);
    spec.stepCount = std::min<std::uint32_t>(spec.stepCount, static_cast<std::uint32_t>(kMaxWeatherSteps));
    for (std::uint32_t k = 0; k < spec.stepCount; ++k) {
      WeatherStep& step = spec.steps[k];
      step.minute = std::clamp(Finite(step.minute, 0.0f), 0.0f, 1440.0f);
      step.kind = static_cast<Weather>(std::min<std::uint8_t>(static_cast<std::uint8_t>(step.kind), 3U));
      step.amount = std::clamp(Finite(step.amount, 1.0f), 0.1f, 3.0f);
    }
    std::stable_sort(
      spec.steps.begin(), spec.steps.begin() + spec.stepCount, [](const WeatherStep& a, const WeatherStep& b) {
      return a.minute < b.minute;
    }
    );

    spec.fogDensity = std::clamp(Finite(spec.fogDensity, 1.0f), 0.0f, 4.0f);
    spec.fogHeight = std::clamp(Finite(spec.fogHeight, 0.0f), 0.0f, 256.0f);
    TidyColour(spec.fogColour, 1.0f);
    spec.fogDawn = std::clamp(Finite(spec.fogDawn, 1.0f), 1.0f, 4.0f);
    spec.haze = std::clamp(Finite(spec.haze, 1.0f), 0.0f, 4.0f);

    // Narrow on purpose: no map or script can take the picture past what a player can still read.
    spec.exposureBias = std::clamp(Finite(spec.exposureBias, 0.0f), -1.5f, 1.5f);
    spec.exposureKey = std::clamp(Finite(spec.exposureKey, 1.0f), 0.5f, 2.0f);
  }

  Spec Merge(
    const Spec& base,
    const Spec& over
  ) noexcept
  {
    Spec out = base;
    const std::uint32_t given = over.given;
    const auto colour = [](float to[3], const float from[3]) {
      std::copy(from, from + 3, to);
    };
    if ((given & kCycle) != 0U) {
      out.cycle = over.cycle;
    }
    if ((given & kHour) != 0U) {
      out.hour = over.hour;
    }
    if ((given & kDayMinutes) != 0U) {
      out.dayMinutes = over.dayMinutes;
    }
    if ((given & kDayShare) != 0U) {
      out.dayShare = over.dayShare;
    }
    if ((given & kNightLight) != 0U) {
      out.nightLight = over.nightLight;
    }
    if ((given & kNightColour) != 0U) {
      colour(out.nightColour, over.nightColour);
    }
    if ((given & kDuskColour) != 0U) {
      colour(out.duskColour, over.duskColour);
    }
    if ((given & kWeather) != 0U) {
      out.weather = over.weather;
      // one kind asked for later ends a programme an earlier layer gave
      if ((given & kProgramme) == 0U) {
        out.stepCount = 0U;
        out.loopMinutes = 0.0f;
      }
    }
    if ((given & kWeatherAmount) != 0U) {
      out.weatherAmount = over.weatherAmount;
    }
    if ((given & kWeatherRamp) != 0U) {
      out.weatherRamp = over.weatherRamp;
    }
    if ((given & kProgramme) != 0U) {
      out.loopMinutes = over.loopMinutes;
      out.stepCount = over.stepCount;
      out.steps = over.steps;
    }
    if ((given & kFogDensity) != 0U) {
      out.fogDensity = over.fogDensity;
    }
    if ((given & kFogHeight) != 0U) {
      out.fogHeight = over.fogHeight;
    }
    if ((given & kFogColour) != 0U) {
      colour(out.fogColour, over.fogColour);
    }
    if ((given & kFogDawn) != 0U) {
      out.fogDawn = over.fogDawn;
    }
    if ((given & kHaze) != 0U) {
      out.haze = over.haze;
    }
    if ((given & kExposureBias) != 0U) {
      out.exposureBias = over.exposureBias;
    }
    if ((given & kExposureKey) != 0U) {
      out.exposureKey = over.exposureKey;
    }
    out.given = base.given | given;
    return out;
  }
} // namespace moho::environment
