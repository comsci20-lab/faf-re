// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: the snow colour both snow passes write (the ground's TWeatherSnow and the units'
// layer in the weather surface pass), as HLSL text each shader source includes.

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
