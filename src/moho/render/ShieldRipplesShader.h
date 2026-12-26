// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// HLSL for ShieldRipples: each dome with a wave on it is drawn once more as a ball of light, added to the frame. A wave
// is one ring that runs along the surface from where it started, with a trough behind it that gives no light; the
// heights of all waves at a pixel are added before anything is lit, so rings that cross are brighter there and a ring
// in another's trough is dark, as on water.

namespace moho
{
  inline constexpr char kShieldRipplesShaderSource[] = R"hlsl(
cbuffer ShieldRippleConstants : register(b0)
{
    row_major float4x4 ViewProjection; // world to clip
    float4 Eye;                        // camera position, then the water's level
    float4 Grid;                       // a ball's cells around and down, how bright the waves are, how much of
                                       // the picture behind them their own light covers (EffectCover.h)
};

struct Dome
{
    float4 place; // its middle, then its radius
    float4 tint;  // the colour of its waves, then its first wave in Waves
    float4 more;  // how many waves it has
};

struct Wave
{
    float4 from;  // where it starts, a direction from the dome's middle; then its age in seconds
    float4 shape; // strength, speed along the surface, its length (the ring and the trough behind it), seconds it lasts
};

StructuredBuffer<Dome> Domes : register(t0);
StructuredBuffer<Wave> Waves : register(t1);

struct RippleVertex
{
    float4 position : SV_Position;
    float3 world : TEXCOORD0;
    nointerpolation float dome : TEXCOORD1;
};

RippleVertex RippleVS(uint vertex : SV_VertexID, uint instance : SV_InstanceID)
{
    static const uint2 kCorner[6] = {uint2(0, 0), uint2(1, 0), uint2(0, 1), uint2(0, 1), uint2(1, 0), uint2(1, 1)};
    const uint around = (uint)Grid.x;
    const uint quad = vertex / 6;
    const uint2 cell = uint2(quad % around, quad / around) + kCorner[vertex % 6];
    const float turn = 6.2831853 * (float)cell.x / Grid.x;
    const float tilt = 3.14159265 * (float)cell.y / Grid.y;
    const float3 outwards = float3(sin(tilt) * cos(turn), cos(tilt), sin(tilt) * sin(turn));
    const Dome dome = Domes[instance];
    RippleVertex result;
    result.world = dome.place.xyz + outwards * dome.place.w;
    // The game fills the depth buffer with the dome's own surface, so the ball is drawn a little towards the camera:
    // at the dome's radius its flat cells and the dome's would hide each other in patches.
    const float3 towards = Eye.xyz - result.world;
    const float3 lifted = result.world + towards * ((0.02 * dome.place.w + 0.1) / max(length(towards), 1.0));
    result.position = mul(float4(lifted, 1.0), ViewProjection);
    result.dome = (float)instance;
    return result;
}

// One wave's height at `along` (the way along the surface from its start) on a ball where that is `angle` round.
float WaveHeight(Wave wave, float along, float angle)
{
    const float behind = wave.from.w * wave.shape.y - along; // how far the front is past this point
    // one ring: its crest takes the first half of the wave's length, a trough half as deep the rest; flat beyond both
    const float through = saturate(behind / wave.shape.z);
    const float ring = sin(6.2831853 * through) * (through < 0.5 ? 1.0 : 0.5);
    // a ring thins as it widens and gathers again on the far side of the ball
    const float gathered = 0.55 + 0.45 / sqrt(max(sin(angle), 0.12));
    const float left = wave.shape.w - wave.from.w;
    const float fade = exp(-1.4 * wave.from.w / wave.shape.w) * saturate(left / (0.25 * wave.shape.w));
    return wave.shape.x * ring * gathered * fade;
}

float4 RipplePS(RippleVertex input) : SV_Target
{
    const Dome dome = Domes[(uint)input.dome];
    const float3 outwards = normalize(input.world - dome.place.xyz);
    const float3 at = dome.place.xyz + outwards * dome.place.w;
    const uint first = (uint)dome.tint.w;
    const uint count = (uint)dome.more.x;
    float height = 0.0;
    float flash = 0.0;
    [loop]
    for (uint i = 0; i < count; ++i) {
        const Wave wave = Waves[first + i];
        const float angle = acos(clamp(dot(outwards, wave.from.xyz), -1.0, 1.0));
        const float along = angle * dome.place.w;
        height += WaveHeight(wave, along, angle);
        const float close = along / (0.12 * dome.place.w + 0.4);
        flash += wave.shape.x * exp(-close * close) * exp(-wave.from.w / 0.3);
    }
    // under steady fire many waves run at once: each then adds less, so the dome ripples and does not turn into stripes
    height *= rsqrt(1.0 + 0.35 * max((float)count - 1.0, 0.0));
    // only what stands above the surface lights up; crests that cross are brighter, up to a limit
    const float crest = 1.0 - exp(-1.5 * max(height, 0.0));
    const float glow = crest * (0.45 + 0.75 * crest);
    const float3 toEye = Eye.xyz - at;
    const float away = length(toEye);
    const float facing = dot(outwards, toEye / max(away, 0.001));
    const float edge = 1.0 - abs(facing);
    // The far side shows through, dimmer. From inside a dome its whole surface is the far side and fills the view,
    // and a wave passing close to the camera would cover the screen: fainter there, and gone right at the camera.
    const float inside = saturate((dome.place.w - length(Eye.xyz - dome.place.xyz)) / (0.15 * dome.place.w));
    const float seen = (1.0 + 0.6 * edge * edge) * (facing < 0.0 ? lerp(0.55, 0.3, inside) : 1.0) *
        saturate(away / (0.6 * dome.place.w + 3.0));
    float3 colour = dome.tint.rgb * glow * seen;
    colour += lerp(dome.tint.rgb, 1.0, 0.5) * (0.35 * min(flash, 1.2) * seen + 0.2 * glow * glow);
    colour *= saturate(1.0 - (Eye.w - at.y) * 0.6); // under water it is soon gone
    colour *= Grid.z;
    return float4(colour, saturate(Grid.w * max(colour.r, max(colour.g, colour.b))));
}
)hlsl";
} // namespace moho
