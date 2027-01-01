// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: the snow colour both snow passes write (the ground's TWeatherSnow and the units'
// layer in the weather surface pass), as HLSL text each shader source includes, and the same worked out on the CPU for
// what the sun's shadow makes of it.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

// When the HDR pass's curve follows (`packedCurve`: the curve x 1000, the exposure x 100, the roll-off's knee; 0 when
// no curve follows), the light that comes out of it as colour `c`: the curve squeezed sunlit snow, near white, to half
// its relief or less.
#define SCFA_WEATHER_SNOW_DISPLAY_HLSL                                                                                 \
  R"hlsl(
float3 WeatherSnowDisplay(float3 c, float packedCurve)
{
    // One return at the end: Direct3D 9's effect compiler refuses a return inside an if.
    float3 result = c;
    if (packedCurve > 0.5) {
        float curve = floor(packedCurve / 1000.0);
        float exposure = floor(fmod(packedCurve, 1000.0)) / 100.0;
        float knee = frac(packedCurve);
        float3 target = pow(saturate(c), 2.2);
        // The curve is undone on the brightness alone, the colour kept as a ratio to it: undone channel by channel,
        // near white it blew the faint blue and the grain's tints up, and any shading laid on later (clouds,
        // occlusion) showed them as a blue cast and speckle. The tint is widened by what the curve's slope will narrow
        // it by, at most 1.5 times, so lit snow stays blue-white and snow below the knee keeps its tint as it is.
        float brightness = max(dot(target, float3(0.3, 0.59, 0.11)), 1.0e-4);
        float linearBrightness = brightness;
        float slope = 1.0;
        if (curve > 1.5) {
            // The roll-off: unchanged below the knee, then knee + span (1 - e^(-over / span)).
            float span = 1.0 - knee;
            float over = max(min(brightness, knee + span * 0.98) - knee, 0.0);
            linearBrightness = min(brightness, knee) - span * log(1.0 - over / span);
            slope = 1.0 - over / span;
        } else {
            // The film curve, x (2.51 x + 0.03) / (x (2.43 x + 0.59) + 0.14) of 1.1 x the light, solved for x.
            float t = min(brightness, 0.98);
            float a = 2.51 - 2.43 * t;
            float b = 0.03 - 0.59 * t;
            linearBrightness = (-b + sqrt(b * b + 0.56 * a * t)) / (2.0 * a) / 1.1;
            float y = 1.1 * linearBrightness;
            float n = y * (2.51 * y + 0.03);
            float d = y * (2.43 * y + 0.59) + 0.14;
            slope = 1.1 * ((5.02 * y + 0.03) * d - n * (4.86 * y + 0.59)) / (d * d);
        }
        float gain = clamp(brightness / max(linearBrightness * slope, 1.0e-4), 1.0, 1.5);
        float3 tinted = max(brightness + (target - brightness) * gain, 0.0);
        result = pow(max(tinted * (linearBrightness / brightness) / exposure, 0.0), 1.0 / 2.2);
    }
    return result;
}
)hlsl"

namespace moho
{
  /**
   * What snow is lit with: the map's light as the snow pass gets it, the hour's colour, the HDR curve packed.
   */
  struct SnowLight
  {
    float sunUp = 1.0f; // the height of the direction to the sun, 0..1
    float multiplier = 1.0f;
    std::array<float, 3> sun{1.0f, 1.0f, 1.0f};
    std::array<float, 3> ambience{};
    std::array<float, 3> fill{};
    std::array<float, 3> tint{1.0f, 1.0f, 1.0f};
    float packedCurve = 0.0f;
  };

  /**
   * `WeatherSnowDisplay` of the shaders.
   */
  [[nodiscard]] inline std::array<float, 3> WeatherSnowDisplay(
    const std::array<float, 3>& c,
    const float packedCurve
  )
  {
    if (packedCurve <= 0.5f) {
      return c;
    }
    const float curve = std::floor(packedCurve / 1000.0f);
    const float exposure = std::max(std::floor(std::fmod(packedCurve, 1000.0f)) / 100.0f, 0.01f);
    const float knee = packedCurve - std::floor(packedCurve);
    std::array<float, 3> target{};
    for (std::size_t i = 0U; i < 3U; ++i) {
      target[i] = std::pow(std::clamp(c[i], 0.0f, 1.0f), 2.2f);
    }
    const float brightness = std::max(0.3f * target[0] + 0.59f * target[1] + 0.11f * target[2], 1.0e-4f);
    float linear = brightness;
    float slope = 1.0f;
    if (curve > 1.5f) {
      const float span = std::max(1.0f - knee, 1.0e-3f);
      const float over = std::max(std::min(brightness, knee + span * 0.98f) - knee, 0.0f);
      linear = std::min(brightness, knee) - span * std::log(1.0f - over / span);
      slope = 1.0f - over / span;
    } else {
      const float t = std::min(brightness, 0.98f);
      const float a = 2.51f - 2.43f * t;
      const float b = 0.03f - 0.59f * t;
      linear = (-b + std::sqrt(b * b + 0.56f * a * t)) / (2.0f * a) / 1.1f;
      const float y = 1.1f * linear;
      const float n = y * (2.51f * y + 0.03f);
      const float d = y * (2.43f * y + 0.59f) + 0.14f;
      slope = 1.1f * ((5.02f * y + 0.03f) * d - n * (4.86f * y + 0.59f)) / (d * d);
    }
    const float gain = std::clamp(brightness / std::max(linear * slope, 1.0e-4f), 1.0f, 1.5f);
    std::array<float, 3> written{};
    for (std::size_t i = 0U; i < 3U; ++i) {
      const float tinted = std::max(brightness + (target[i] - brightness) * gain, 0.0f);
      written[i] = std::pow(tinted * (linear / brightness) / exposure, 1.0f / 2.2f);
    }
    return written;
  }

  /**
   * The factor the sun's shadow puts on the frame's colour of level snow near the camera, per colour: the snow pass
   * (WeatherSnowPS) lights shaded and open snow, and both go through the curve it writes with.
   */
  [[nodiscard]] inline std::array<float, 3> SnowShadowFactor(
    const SnowLight& light
  )
  {
    constexpr float kWrap = 0.25f;
    constexpr std::array<float, 3> kSnow{0.9f, 0.92f, 0.95f};
    constexpr std::array<float, 3> kColdSky{0.86f, 0.93f, 1.07f};
    const float openLit = std::clamp((light.sunUp + kWrap) / (1.0f + kWrap), 0.0f, 1.0f);
    std::array<float, 3> open{};
    std::array<float, 3> shaded{};
    for (std::size_t i = 0U; i < 3U; ++i) {
      const float sky = light.ambience[i] * kColdSky[i];
      const float all = light.sun[i] * openLit + sky;
      const float openSun = std::max(light.multiplier * all + light.fill[i] * (1.0f - all), 0.05f);
      const float shade = std::max(light.multiplier * sky + light.fill[i] * (1.0f - sky), 0.0f);
      open[i] = kSnow[i] * light.tint[i];
      shaded[i] = open[i] * std::min(shade / openSun, 1.0f);
    }
    const std::array<float, 3> openWritten = WeatherSnowDisplay(open, light.packedCurve);
    const std::array<float, 3> shadedWritten = WeatherSnowDisplay(shaded, light.packedCurve);
    std::array<float, 3> factor{};
    for (std::size_t i = 0U; i < 3U; ++i) {
      factor[i] = std::clamp(shadedWritten[i] / std::max(openWritten[i], 1.0e-3f), 0.02f, 1.0f);
    }
    return factor;
  }
} // namespace moho
