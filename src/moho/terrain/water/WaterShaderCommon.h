// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// HLSL shared by the water simulation shader (compute), the patched water effect (pixel) and the headless lab
// (tools/watersimlab), so that the lab renders the foam with the very code of the game. Plain HLSL: no effect-file
// syntax, no samplers.
namespace moho::water
{
  // Hash-based value noise: smooth, no texture, no periodicity (a sum of sines shows as regular chevrons).
  constexpr char kWaterNoiseHlsl[] = R"HLSL(
// float-only hash of a lattice point (Dave Hoskins, "hash without sine"): the effect compiler of the shipped water shader has no integer ops
float ScfaNoiseCorner(float2 i)
{
    float3 p3 = frac(float3(i.x, i.y, i.x) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return frac((p3.x + p3.y) * p3.z);
}

// 0 .. 1, smooth
float ScfaNoise2(float2 p)
{
    float2 f = floor(p);
    float2 u = p - f;
    u = u * u * (3.0 - 2.0 * u);
    float a = ScfaNoiseCorner(f);
    float b = ScfaNoiseCorner(f + float2(1.0, 0.0));
    float c = ScfaNoiseCorner(f + float2(0.0, 1.0));
    float d = ScfaNoiseCorner(f + float2(1.0, 1.0));
    return lerp(lerp(a, b, u.x), lerp(c, d, u.x), u.y);
}
)HLSL";

  // Gradient noise (Perlin): -0.5 .. 0.5 around 0.5 after the shift, and unlike the value noise above it has no lattice
  // aligned look: used with a turned domain it is what the foam is made of (value noise ridges run along the lattice
  // and the foam showed them as a grid).
  constexpr char kWaterGradientNoiseHlsl[] = R"HLSL(
float2 ScfaGradDir(float2 i)
{
    float a = 6.2831853 * ScfaNoiseCorner(i + float2(5.3, 11.7));
    return float2(cos(a), sin(a));
}

// 0 .. 1 (about 0.1 .. 0.9), smooth, C2
float ScfaGradNoise(float2 p)
{
    float2 f = floor(p);
    float2 u = p - f;
    float2 q = u * u * u * (u * (u * 6.0 - 15.0) + 10.0);
    float a = dot(ScfaGradDir(f), u);
    float b = dot(ScfaGradDir(f + float2(1.0, 0.0)), u - float2(1.0, 0.0));
    float c = dot(ScfaGradDir(f + float2(0.0, 1.0)), u - float2(0.0, 1.0));
    float d = dot(ScfaGradDir(f + float2(1.0, 1.0)), u - float2(1.0, 1.0));
    return saturate(0.5 + 1.1 * lerp(lerp(a, b, q.x), lerp(c, d, q.x), q.y));
}

// the domain turned by 33 degrees: the next octave of a sum must not share the axes of the last
float2 ScfaTurn(float2 p)
{
    return float2(0.8387 * p.x - 0.5446 * p.y, 0.5446 * p.x + 0.8387 * p.y);
}
)HLSL";

  // The foam field follows the water. Break it into patches at fixed world scales: changing the size of a bubble
  // with the footprint of a pixel makes the whole pattern slide over the surface as the camera moves.
  constexpr char kWaterFoamLookHlsl[] = R"HLSL(
// Fade an octave to its mean before its features get smaller than a few pixels.
float ScfaFoamGrain(float2 p, float frequency, float footprint)
{
    float visible = 1.0 - smoothstep(0.30, 0.95, footprint * frequency);
    return visible * (ScfaGradNoise(p * frequency) - 0.5);
}

float ScfaFoamAmount(float foam, float2 xz, float sumA)
{
    float pix = max(fwidth(xz.x), fwidth(xz.y));
    if (foam < 0.01)
    {
        return 0.0;
    }

    // The moving crest texture breaks up the edge, but cannot make foam where the simulation has none.
    float density = saturate(foam * (1.65 + 0.25 * saturate(sumA * 0.5)) / (1.0 + 1.15 * foam));
    float2 p = ScfaTurn(xz);
    float2 curl = float2(ScfaFoamGrain(p, 0.85, pix), ScfaFoamGrain(p + float2(7.1, 4.3), 0.85, pix));
    float2 q = p + 0.34 * curl;
    float clumps = ScfaFoamGrain(q, 1.35, pix);
    float threads = ScfaFoamGrain(ScfaTurn(q), 4.1, pix);
    float spray = ScfaFoamGrain(ScfaTurn(p - 0.11 * curl), 9.0, pix);
    float bubbles = ScfaFoamGrain(q, 19.0, pix);

    // Dense wash hangs together as streaky clumps; as it thins it turns into a milky, streaked veil. The fine spray
    // and bubble octaves only roughen it: strong, they made every patch a field of hard white flecks.
    float broken = density + 0.44 * clumps + 0.62 * threads + 0.3 * spray + 0.2 * bubbles;
    float patches = smoothstep(0.4, 1.25, broken);
    float veil = 0.3 * density * saturate(0.75 + threads);
    return lerp(veil, 0.62, patches) * smoothstep(0.01, 0.62, density);
}
)HLSL";
} // namespace moho::water
