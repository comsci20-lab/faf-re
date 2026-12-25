// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// HLSL shared by what is laid on the ground (WreckGround, HitMarks), put before their own source: noise, the
// heightfield copy (GroundHeights) and SkySim's sun on the ground.

namespace moho
{
  inline constexpr char kGroundPatchShaderSource[] = R"hlsl(
StructuredBuffer<uint> TerrainHeights : register(t1); // two 16-bit samples per element, row by row
StructuredBuffer<float4> SunOnGround : register(t3);  // SkySim's: the clouds' darkening, whether the sun gets there

float Hash(float3 p)
{
    p = frac(p * float3(0.1031, 0.1030, 0.0973));
    p += dot(p, p.yzx + 33.33);
    return frac((p.x + p.y) * p.z);
}

float Noise(float2 p, float seed)
{
    const float2 i = floor(p);
    const float2 f = p - i;
    const float2 u = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(Hash(float3(i, seed)), Hash(float3(i + float2(1, 0), seed)), u.x),
                lerp(Hash(float3(i + float2(0, 1), seed)), Hash(float3(i + float2(1, 1), seed)), u.x), u.y);
}

// Three turned octaves, 0..1: no lattice shows.
float Cloud(float2 p, float seed)
{
    const float2x2 turn = float2x2(1.62, 1.26, -1.26, 1.62);
    float sum = Noise(p, seed) * 0.53;
    p = mul(turn, p) + 7.3;
    sum += Noise(p, seed + 1.7) * 0.30;
    p = mul(turn, p) + 3.1;
    return sum + Noise(p, seed + 5.9) * 0.17;
}

// `field` has the samples across and down, then the world units between them.
float FieldHeight(int2 cell, float4 field)
{
    cell = clamp(cell, int2(0, 0), int2(field.xy) - 1);
    const uint index = (uint)cell.y * (uint)field.x + (uint)cell.x;
    const uint pair = TerrainHeights[index >> 1];
    return (float)(((index & 1) != 0) ? (pair >> 16) : (pair & 0xFFFF)) * 0.0078125;
}

float FieldHeightAt(float2 world, float4 field)
{
    const float2 xz = world / field.z;
    const float2 base = floor(xz);
    const float2 f = xz - base;
    const int2 c = int2(base);
    return lerp(lerp(FieldHeight(c, field), FieldHeight(c + int2(1, 0), field), f.x),
                lerp(FieldHeight(c + int2(0, 1), field), FieldHeight(c + int2(1, 1), field), f.x), f.y);
}

// The sun on the ground at a pixel, 0..1: SkySim's, or all of it when there is none (`known` 0).
float SunAt(int2 pixel, float4 view, float known)
{
    if (known < 0.5) {
        return 1.0;
    }
    const int2 size = int2(ceil(view.zw * 0.5));
    const int2 cell = clamp((pixel - int2(view.xy)) / 2, int2(0, 0), size - 1);
    const float2 sun = SunOnGround[cell.y * size.x + cell.x].xy;
    return sun.y * (1.0 - sun.x);
}
)hlsl";
} // namespace moho
