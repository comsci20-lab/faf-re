// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation.
//
// HLSL for `ren_Weather` (Weather.h): rain, snow and storms drawn by the client.
//  - `PrecipitationVS`/`PS`: instanced quads, one per drop or flake, in a box around the camera. Each particle's
//    place is a hash of its index plus its fall since time 0, wrapped into the box, so particles keep their place in
//    the world while the box follows the camera. Rain is a streak along the fall over a short exposure time, flakes
//    are soft dots that sway; both keep at least a minimum width in pixels and fade at the box's edges and at
//    strategic zoom. Depth-tested against the scene, so terrain and units hide what lies behind them.
//  - `SurfaceCS` reads the scene depth: the ground's slope from neighbouring depths, its height against the map's
//    heightfield (whether the pixel is ground or a unit), and a noise mask for puddles. It writes one packed colour
//    and opacity per pixel: rain darkens the ground and fills puddles in flat spots with the sky's colour, snow covers
//    upward-facing ground (less on units), a storm's lightning flashes, and rain dims the light. Wet ground is
//    darker and deeper in colour and stays matte, with a soft sheen at most; only puddles, in hollows and on level
//    spots, mirror the sky and the sun. Its slope is the heightfield's; nothing is drawn under the water's surface.
//  - `SurfaceCompositeVS`/`PS` blends the layers over the frame (alpha blending; alpha untouched), and
//    `SurfaceSpecularPS` adds the reflected light.
// The scene depth is the depth target bound when the dispatch runs (`readBoundDepth`), at t6; on Vulkan binding 10.

#include "moho/render/SunShadowHlsl.h"
#include "moho/render/WeatherSnowTone.h"

namespace moho
{
  inline constexpr char kWeatherShaderSource[] = SCFA_WEATHER_SNOW_DISPLAY_HLSL R"hlsl(
cbuffer WeatherConstants : register(b0)
{
    row_major float4x4 ViewProjection;        // world to clip, for the particles
    row_major float4x4 InverseViewProjection; // without the camera's position: world = p.xyz / p.w + Eye.xyz
    float4 ViewRect;   // origin and size of the view, in target pixels
    float4 Eye;        // camera position, then how far the particles show at strategic zoom (0..1)
    float4 Box;        // particle box: lowest corner, size; SurfaceCS: water level, ground snow on, HDR curve
    float4 Fall;       // particle velocity (world units per second), then time in seconds
    float4 Particle;   // kind (1 rain, 2 snow), smallest width in pixels, streak time (s), opacity
    float4 Sun;        // direction towards the sun, then the lightning flash (0..1)
    float4 SunColor;   // the sun's light, then wetness (0..1)
    float4 Ambient;    // the ambient light, then snow cover (0..1)
    float4 SkyTint;    // the sky's colour (display values), then how much the rain dims the light (0..1)
    float4 Grid;       // heightfield width and depth, particles, the projection's vertical scale
    row_major float4x4 ShadowMatrix; // SurfaceCS: world to the sun's clip space, the effects' ShadowMatrix
    float4 ShadowParams;             // 1 when ShadowMap holds this frame's sun shadow, then the map's shadow fill colour
    float4 ShadowCascades[9];        // the effects' scfa_ShadowCascades (scfa/gal/effects/ShadowCascades.h)
    float4 MapSun;                   // SurfaceCS: the map's sun colour and lighting multiplier, as the terrain gets them
    float4 MapAmbience;              // SurfaceCS: the map's sun ambience, then how hard rain falls now (0..1)
    float4 DayTint;                  // the hour's light against the map's own, for the snow, the puddles and the drops
    // SurfaceCS, wet ground: how much it darkens, how much deeper its colour gets (-1 without SceneColour), the sheen
    // of rough ground, and how far puddles spread
    float4 WetLook;
};

RWStructuredBuffer<uint> SurfaceOut : register(u0);
StructuredBuffer<uint> SurfaceIn : register(t0);
StructuredBuffer<uint> TerrainHeights : register(t1); // two 16-bit samples per element, row by row
// One cell per 2 world units: the ground's slope (x, z of its normal) and how far it lies under the land 4 units round
// it, as half floats; built by FieldInfoCS when the heightfield changes.
RWStructuredBuffer<uint2> FieldInfoOut : register(u1);
StructuredBuffer<uint2> FieldInfo : register(t2);
static const float kPi = 3.14159265;

#ifdef __spirv__
[[vk::binding(10, 0)]]
#endif
Texture2D<float> SceneDepth : register(t6);
// SurfaceCS: the frame so far, for the colour of the ground under the water.
Texture2D<float4> SceneColour : register(t5);
)hlsl" SCFA_MESH_SUN_SEEN_HLSL R"hlsl(

float3 Hash3(uint n)
{
    uint3 v = uint3(n * 1664525u + 1013904223u, n * 22695477u + 1u, n * 1103515245u + 12345u);
    v ^= v >> 16;
    v *= 0x7feb352du;
    v ^= v >> 15;
    v *= 0x846ca68bu;
    v ^= v >> 16;
    return float3(v & 0xFFFFFFu) / 16777216.0;
}

struct ParticleOut
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
};

ParticleOut Cull()
{
    ParticleOut o;
    o.position = float4(2.0, 2.0, 2.0, 1.0); // outside the clip volume
    o.uv = 0.0;
    o.color = 0.0;
    return o;
}

ParticleOut PrecipitationVS(uint vertexId : SV_VertexID, uint instanceId : SV_InstanceID)
{
    const float3 seed = Hash3(instanceId);
    const float time = Fall.w;
    const float size = Box.w;
    float3 world = seed * size * 4.0 + Fall.xyz * time;
    if (Particle.x > 1.5) {
        // Flakes sway.
        world.x += sin(time * 1.3 + seed.x * 40.0) * 0.4;
        world.z += cos(time * 1.1 + seed.z * 40.0) * 0.4;
    }
    const float3 inBox = frac((world - Box.xyz) / size);
    const float3 p = Box.xyz + inBox * size;
    // Fade near the box's faces, where particles wrap round.
    const float3 edge = min(inBox, 1.0 - inBox);
    const float edgeFade = saturate(min(edge.x, min(edge.y, edge.z)) * 8.0);

    const float4 a = mul(float4(p, 1.0), ViewProjection);
    const float3 tail = (Particle.x > 1.5) ? p : p - Fall.xyz * Particle.z;
    const float4 b = mul(float4(tail, 1.0), ViewProjection);
    if (a.w <= 0.05 || b.w <= 0.05 || edgeFade <= 0.0) {
        return Cull();
    }
    const float2 pixels = ViewRect.zw * 0.5;
    const float2 sa = a.xy / a.w * pixels;
    const float2 sb = b.xy / b.w * pixels;
    float2 along = sb - sa;
    const float length2 = dot(along, along);
    along = length2 > 1.0e-4 ? along * rsqrt(length2) : float2(0.0, 1.0);
    const float2 across = float2(-along.y, along.x);

    // World size of a drop or flake, in pixels at its distance; at least the smallest width.
    // Flakes differ in size, from 0.6 to 1.4 times the usual.
    const float worldWidth = (Particle.x > 1.5) ? 0.035 * (0.6 + 0.8 * seed.y) : 0.02;
    const float projected = worldWidth * pixels.y * Grid.w / a.w;
    const float width = clamp(projected, Particle.y, Particle.x > 1.5 ? 1.0e3 : 2.5); // rain stays thin lines
    const float thin = saturate(projected / Particle.y); // particles thinner than a pixel are fainter

    static const float2 corners[6] = {
        float2(0.0, 0.0), float2(1.0, 0.0), float2(0.0, 1.0),
        float2(0.0, 1.0), float2(1.0, 0.0), float2(1.0, 1.0),
    };
    const float2 c = corners[vertexId % 6];
    float2 screen;
    float depthW;
    float depthZ;
    if (Particle.x > 1.5) {
        // A square flake round its centre.
        screen = sa + (c.x - 0.5) * width * across + (c.y - 0.5) * width * along;
        depthW = a.w;
        depthZ = a.z;
    } else {
        // A streak from the head to the tail, one width wide, and half a width past each end.
        const float2 head = sa - along * width * 0.5;
        const float2 end = sb + along * width * 0.5;
        screen = lerp(head, end, c.y) + (c.x - 0.5) * width * across;
        depthW = lerp(a.w, b.w, c.y);
        depthZ = lerp(a.z, b.z, c.y);
    }
    ParticleOut o;
    o.position = float4(screen / pixels * depthW, depthZ, depthW);
    o.uv = c;
    const float3 kGrey = float3(0.3, 0.59, 0.11);
    float3 lit = Ambient.rgb + SunColor.rgb * 0.6;
    float seen = 1.0;
    if (Particle.x > 1.5) {
        // Flakes read white whatever the sun's tint.
        lit = lerp(lit, dot(lit, kGrey), 0.7);
    } else {
        // Drops show the overcast sky's grey, not the hidden sun's colour, a little darker when the hour is dark.
        const float sky = clamp(dot(SkyTint.rgb, kGrey), 0.35, 0.7) * lerp(1.0, dot(DayTint.rgb, kGrey), 0.6);
        lit = sky * float3(0.95, 0.99, 1.05);
        // Looking along their fall they would cover the ground with long lines: they are fainter there.
        const float steep = dot(normalize(p - Eye.xyz), normalize(Fall.xyz));
        seen = lerp(1.0, 0.35, steep * steep);
    }
    const float flash = Sun.w;
    o.color = float4(saturate(lit + flash), Particle.w * edgeFade * Eye.w * lerp(0.35, 1.0, thin) * seen);
    return o;
}

float4 PrecipitationPS(ParticleOut i) : SV_Target
{
    float shape;
    if (Particle.x > 1.5) {
        const float2 d = i.uv * 2.0 - 1.0;
        shape = saturate(1.0 - dot(d, d));
    } else {
        shape = (1.0 - abs(i.uv.x * 2.0 - 1.0)) * saturate(min(i.uv.y, 1.0 - i.uv.y) * 4.0);
    }
    const float alpha = i.color.a * shape;
    if (alpha <= 0.002) {
        discard;
    }
    return float4(i.color.rgb, alpha);
}

// The sim's heightfield: one sample per world unit, raw heights in 1/128 units.
float FieldHeight(int2 cell)
{
    cell = clamp(cell, int2(0, 0), int2(Grid.xy) - 1);
    const uint index = (uint)cell.y * (uint)Grid.x + (uint)cell.x;
    const uint pair = TerrainHeights[index >> 1];
    return (float)(((index & 1) != 0) ? (pair >> 16) : (pair & 0xFFFF)) * 0.0078125;
}

float FieldHeightAt(float2 xz)
{
    const float2 base = floor(xz);
    const float2 f = xz - base;
    const int2 c = int2(base);
    return lerp(lerp(FieldHeight(c), FieldHeight(c + int2(1, 0)), f.x), lerp(FieldHeight(c + int2(0, 1)), FieldHeight(c + int2(1, 1)), f.x), f.y);
}

uint2 FieldInfoSize()
{
    return uint2((uint)ceil(Grid.x * 0.5), (uint)ceil(Grid.y * 0.5));
}

[numthreads(8, 8, 1)]
void FieldInfoCS(uint3 id : SV_DispatchThreadID)
{
    const uint2 size = FieldInfoSize();
    if (id.x >= size.x || id.y >= size.y) {
        return;
    }
    const float2 xz = float2(id.xy) * 2.0;
    const float hx = FieldHeightAt(xz + float2(1.5, 0.0)) - FieldHeightAt(xz - float2(1.5, 0.0));
    const float hz = FieldHeightAt(xz + float2(0.0, 1.5)) - FieldHeightAt(xz - float2(0.0, 1.5));
    const float3 n = normalize(float3(-hx, 3.0, -hz));
    const float centre = FieldHeightAt(xz);
    const float around = (FieldHeightAt(xz + float2(4.0, 0.0)) + FieldHeightAt(xz - float2(4.0, 0.0)) +
                          FieldHeightAt(xz + float2(0.0, 4.0)) + FieldHeightAt(xz - float2(0.0, 4.0))) * 0.25;
    FieldInfoOut[id.y * size.x + id.x] = uint2(f32tof16(n.x) | (f32tof16(n.z) << 16), f32tof16(around - centre));
}

// The ground's normal (xyz) and hollowness (w) at a point, bilinear between the grid's cells.
float4 FieldInfoAt(float2 xz)
{
    const uint2 size = FieldInfoSize();
    const float2 at = xz * 0.5;
    const float2 base = floor(at);
    const float2 f = at - base;
    const int2 c0 = clamp(int2(base), int2(0, 0), int2(size) - 1);
    const int2 c1 = clamp(int2(base) + 1, int2(0, 0), int2(size) - 1);
    const uint2 a = FieldInfo[c0.y * size.x + c0.x];
    const uint2 b = FieldInfo[c0.y * size.x + c1.x];
    const uint2 c = FieldInfo[c1.y * size.x + c0.x];
    const uint2 d = FieldInfo[c1.y * size.x + c1.x];
    const float3 va = float3(f16tof32(a.x), f16tof32(a.x >> 16), f16tof32(a.y));
    const float3 vb = float3(f16tof32(b.x), f16tof32(b.x >> 16), f16tof32(b.y));
    const float3 vc = float3(f16tof32(c.x), f16tof32(c.x >> 16), f16tof32(c.y));
    const float3 vd = float3(f16tof32(d.x), f16tof32(d.x >> 16), f16tof32(d.y));
    const float3 v = lerp(lerp(va, vb, f.x), lerp(vc, vd, f.x), f.y);
    const float y = sqrt(saturate(1.0 - v.x * v.x - v.y * v.y));
    return float4(normalize(float3(v.x, y, v.y)), v.z);
}


float3 ScenePosition(int2 pixel, float depth)
{
    const float2 local = (float2(pixel) + 0.5 - ViewRect.xy) / ViewRect.zw;
    const float4 world = mul(float4(local.x * 2.0 - 1.0, 1.0 - local.y * 2.0, depth, 1.0), InverseViewProjection);
    return world.xyz / world.w + Eye.xyz;
}

float Noise2(float2 p)
{
    const float2 base = floor(p);
    const float2 f = p - base;
    const float2 w = f * f * (3.0 - 2.0 * f);
    const int2 c = int2(base);
    const float a = Hash3((uint)(c.x * 73856093) ^ (uint)(c.y * 19349663)).x;
    const float b = Hash3((uint)((c.x + 1) * 73856093) ^ (uint)(c.y * 19349663)).x;
    const float d = Hash3((uint)(c.x * 73856093) ^ (uint)((c.y + 1) * 19349663)).x;
    const float e = Hash3((uint)((c.x + 1) * 73856093) ^ (uint)((c.y + 1) * 19349663)).x;
    return lerp(lerp(a, b, w.x), lerp(d, e, w.x), w.y);
}

// The ground snow pass's hash and gradient noise (WeatherSnow.h), so the drift here is the same at the same place.
float SnowHash(float2 c)
{
    float3 q = frac(c.xyx * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return frac((q.x + q.y) * q.z);
}

float SnowGradientNoise(float2 p)
{
    const float2 cell = floor(p);
    const float2 f = p - cell;
    const float2 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    float corner[4];
    [unroll] for (int i = 0; i < 4; ++i) {
        const float2 o = float2(i & 1, i >> 1);
        const float angle = SnowHash(cell + o) * 6.2831853;
        corner[i] = dot(float2(cos(angle), sin(angle)), f - o);
    }
    return lerp(lerp(corner[0], corner[1], u.x), lerp(corner[2], corner[3], u.x), u.y) * 1.4;
}

float SnowDrift(float2 xz)
{
    const float2 a = float2(dot(xz, float2(0.8, 0.6)), dot(xz, float2(-0.6, 0.8)));
    const float2 b = float2(dot(xz, float2(0.28, -0.96)), dot(xz, float2(0.96, 0.28)));
    return saturate(0.5 + 0.42 * SnowGradientNoise(a / 26.0) + 0.22 * SnowGradientNoise(b / 7.3 + 17.0));
}

uint PackColor(float4 c)
{
    const uint4 v = (uint4)round(saturate(c) * 255.0);
    return v.r | (v.g << 8) | (v.b << 16) | (v.a << 24);
}

float4 UnpackColor(uint v)
{
    return float4(v & 0xFF, (v >> 8) & 0xFF, (v >> 16) & 0xFF, v >> 24) / 255.0;
}

// Layer `rgb` over what is kept so far with opacity `a`.
void Layer(inout float3 add, inout float keep, float3 rgb, float a)
{
    add = add * (1.0 - a) + rgb * a;
    keep *= 1.0 - a;
}

// The water's normal at `xz` under rain. Up close, each half-unit cell gets a drop in some cycles only (a cycle is
// 0.8 to 1.4 s, its own per cell), of its own size; its ring is a short damped wave spreading out and fading, which
// tilts the normal along the ring, so a drop shows as the reflection bending, not as a drawn circle. Further out,
// where a ring is under a pixel, two layers of soft noise drifting slowly in opposite directions roughen the surface
// a little: calm, with no pattern that jumps from frame to frame.
float3 RainyWaterNormal(float2 xz, float near, out float roughness)
{
    float2 tilt = 0.0;
    if (near > 0.0) {
        const float2 cellCoord = xz / 0.55;
        [unroll]
        for (int oy = -1; oy <= 1; ++oy) {
            [unroll]
            for (int ox = -1; ox <= 1; ++ox) {
                const int2 cell = int2(floor(cellCoord)) + int2(ox, oy);
                const float3 r = Hash3((uint)(cell.x * 73856093) ^ (uint)(cell.y * 19349663));
                const float period = 0.8 + r.z * 0.6;
                const float phase = Fall.w / period + r.x;
                const float cycle = floor(phase);
                const float3 q = Hash3((uint)(cell.x * 83492791) ^ (uint)(cell.y * 2654435761u) ^ (uint)cycle * 97u);
                if (q.z < 0.45) {
                    const float age = phase - cycle;
                    const float2 centreAt = (float2(cell) + 0.15 + q.xy * 0.7) * 0.55;
                    const float2 offset = xz - centreAt;
                    const float d = max(length(offset), 1.0e-4);
                    const float x = (d - age * (0.25 + q.x * 0.3)) / 0.04;
                    const float slope = sin(x * 3.0) * exp(-x * x) * (1.0 - age) * (1.0 - age) * 0.6;
                    tilt += offset / d * slope;
                }
            }
        }
        tilt *= near;
    }
    const float2 drift = float2(0.35, 0.2) * Fall.w;
    const float2 soft = float2(Noise2(xz / 0.9 + drift) - Noise2(xz / 0.9 - drift + 23.0),
                               Noise2(xz / 0.9 + drift.yx + 51.0) - Noise2(xz / 0.9 - drift.yx + 7.0));
    tilt += soft * 0.08 * (1.0 - near);
    roughness = lerp(0.05, 0.1, 1.0 - near);
    return normalize(float3(tilt.x, 1.0, tilt.y));
}

// Light the water reflects towards the camera under rain, through the normal `n`: the sky (brighter towards the
// horizon) by Fresnel, and the sun (GGX) as a soft patch that levels off well below white. Rain tilts the surface by
// more than a narrow highlight is wide, so that would break up into hard white shapes.
float3 WaterReflection(float3 n, float3 view)
{
    const float nv = max(dot(n, view), 1.0e-3);
    const float fresnel = 0.02 + 0.98 * pow(1.0 - nv, 5.0);
    const float3 reflected = reflect(-view, n);
    // An overcast sky (the map's horizon colour, greyed), darker towards the zenith.
    const float3 sky = lerp(SkyTint.rgb, dot(SkyTint.rgb, float3(0.3, 0.59, 0.11)), 0.6) * lerp(0.9, 0.5, saturate(reflected.y));
    const float a2 = 0.3 * 0.3 * 0.3 * 0.3;
    const float3 h = normalize(Sun.xyz + view);
    const float nl = saturate(dot(n, Sun.xyz));
    const float nh = saturate(dot(n, h));
    const float d = a2 / (kPi * pow(nh * nh * (a2 - 1.0) + 1.0, 2.0));
    const float sunF = 0.02 + 0.98 * pow(1.0 - saturate(dot(view, h)), 5.0);
    const float bright = d * sunF * nl / max(4.0 * nv, 1.0e-3);
    // the clouds take most of the sun, as they do on wet ground
    const float3 sun = SunColor.rgb * 2.5 * (1.0 - 0.6 * saturate(MapAmbience.w * 1.4));
    return sky * fresnel + sun * (bright / (1.0 + 6.0 * bright));
}

// The brightness of the overcast sky that wet surfaces mirror: the map's sky at its hour of the day.
float OvercastSky()
{
    return dot(SkyTint.rgb * DayTint.rgb, float3(0.3, 0.59, 0.11));
}

// A water film on a hull (GGX, a water F0 of 0.02): the sky by Fresnel and the sun's highlight, broken by fine bumps
// so it glistens instead of lying as one sheet. The bumps fade out where they would be smaller than a pixel.
float3 WetHullLight(float3 p, float3 n, float3 view, float distance, float wet, float raining)
{
    const float roughness = lerp(0.6, 0.3, wet);
    const float bumpReach = saturate((120.0 - distance) / 60.0);
    const float2 bump = float2(Noise2(p.xz / 0.35) - 0.5, Noise2(p.xz / 0.35 + 13.0) - 0.5) * 0.4 * bumpReach;
    const float3 nm = normalize(float3(n.x + bump.x, n.y, n.z + bump.y));
    const float a2 = roughness * roughness * roughness * roughness;
    const float3 h = normalize(Sun.xyz + view);
    const float nl = saturate(dot(nm, Sun.xyz));
    const float nv = max(dot(nm, view), 1.0e-3);
    const float nh = saturate(dot(nm, h));
    const float vh = saturate(dot(view, h));
    const float d = a2 / (kPi * pow(nh * nh * (a2 - 1.0) + 1.0, 2.0));
    const float k = roughness * roughness * 0.5;
    const float g = (nl / (nl * (1.0 - k) + k)) * (nv / (nv * (1.0 - k) + k));
    const float f = 0.02 + 0.98 * pow(1.0 - vh, 5.0);
    // clouds hide most of the sun while it rains, and no hull, stone or cliff flashes white
    const float3 sun = SunColor.rgb * 2.5 * (1.0 - 0.7 * saturate(raining * 1.4));
    const float3 sunSpec = sun * min(d * g * f / max(4.0 * nv, 1.0e-3), 0.3);
    // The mirror of the sky is capped and fades past 150 units. Under rain that sky is overcast grey.
    const float far = saturate((260.0 - distance) / 110.0);
    const float envF = min((0.02 + 0.98 * pow(1.0 - nv, 5.0)) * (1.0 - roughness), 0.2);
    const float3 overcast = OvercastSky() * 0.7;
    return (sunSpec * far + overcast * envF * lerp(0.1, 1.0, far)) * wet;
}

// How far a pixel's ground is lighter (above 0) or darker than the ground a fifth of a unit round it in the frame so
// far: the sand's ripples, clods and stones as the light picks them out. 0 where they are smaller than a pixel.
float GroundRelief(int2 pixel, float brightness, float pixelSize)
{
    const float seen = saturate((0.22 - pixelSize) / 0.12);
    [branch] if (seen <= 0.0) {
        return 0.0;
    }
    const int reach = (int)clamp(0.2 / pixelSize, 1.0, 12.0);
    const int2 low = int2(ViewRect.xy);
    const int2 last = int2(ViewRect.xy + ViewRect.zw) - 1;
    static const int2 kRound[4] = {int2(1, 1), int2(-1, 1), int2(1, -1), int2(-1, -1)};
    float around = 0.0;
    [unroll] for (int i = 0; i < 4; ++i) {
        around += dot(max(SceneColour.Load(int3(clamp(pixel + kRound[i] * reach, low, last), 0)).rgb, 0.0), 0.0833);
    }
    return clamp(brightness / max(around, 1.0e-3) - 1.0, -0.5, 0.5) * seen;
}

// How high water stands at `xz` against the ground, before the amount of rain is taken into account: broad pools with
// smaller ones (left out as `close` falls to 0), more of them where the land is `damp`, their rims broken by the
// ground's own relief.
float PuddleLevel(float2 xz, float hollow, float damp, float relief, float close)
{
    const float2 a = float2(dot(xz, float2(0.8, 0.6)), dot(xz, float2(-0.6, 0.8)));
    const float2 b = float2(dot(xz, float2(0.28, -0.96)), dot(xz, float2(0.96, 0.28)));
    float level = 0.5 + 0.32 * SnowGradientNoise(a / 9.0 + 41.0);
    [branch] if (close > 0.0) {
        level += 0.2 * close * SnowGradientNoise(b / 2.9 + 5.0);
    }
    level += 0.16 * damp - 0.22 * relief;
    // a hollow gathers water; the foot of a cliff counts as one only a little, or a straight strip would line it
    return level + clamp(hollow * 0.9, -0.25, 0.15 * saturate(1.6 - hollow));
}

// Wet ground: rain soaks into it, so it gets darker and deeper in colour, unevenly, and stays matte with a soft sheen.
// Water gathers in hollows and on level spots, and only that water mirrors the sky and the sun.
void WetGround(int2 pixel, float3 p, float3 n, float hollow, float3 view, float distance, float wet, float raining,
               float ground, inout float3 add, inout float keep, inout float3 spec, out float puddle)
{
    const float facing = saturate(n.y);
    const float3 colour = WetLook.y >= 0.0 ? max(SceneColour.Load(int3(pixel, 0)).rgb, 0.0) : 0.5;
    const float strongest = max(colour.r, max(colour.g, colour.b));
    // grass drinks the water: hardly a puddle, no sheen
    const float green = saturate((colour.g - max(colour.r, colour.b)) / max(strongest, 1.0e-3) * 6.0);
    const float pixelSize = distance * 0.0014 / max(dot(n, view), 0.2);
    float relief = 0.0;
    [branch] if (WetLook.y >= 0.0 && any(WetLook.xzw > 0.0)) {
        relief = GroundRelief(pixel, dot(colour, 0.3333), pixelSize);
    }
    // Some stretches of land hold far more water than others, whatever the camera's height.
    const float2 stretch = float2(dot(p.xz, float2(0.6, 0.8)), dot(p.xz, float2(-0.8, 0.6)));
    const float damp = SnowGradientNoise(stretch / 34.0 + 61.0);
    // From the strategic view the land is damp here and there, with no puddle to make out.
    const float high = saturate((Eye.y - p.y - 80.0) / 70.0);
    const float level = PuddleLevel(p.xz, hollow, damp, relief, 1.0 - high) - 0.16 * green;
    const float bar = lerp(1.05, 0.76 - 0.1 * WetLook.w, wet); // the level water reaches; lower as the ground fills
    const float flat = saturate((facing - 0.972) / 0.02) * ground * saturate(WetLook.w * 8.0);
    const float rim = max(0.015, pixelSize * 0.05);
    puddle = smoothstep(0.0, rim, level - bar) * flat;
    puddle *= 1.0 - high;
    const float depth = saturate((level - bar) / 0.07); // shallow at the rim, where the soil still shows
    // the soil next to a puddle is soaked through
    const float soaked = saturate((level - bar + 0.09) / 0.09) * flat * (1.0 - high);

    // Steep ground sheds the water; level ground drinks it in broad uneven patches, and most between its own ripples
    // and clods. Dark soil has little left to lose.
    const float drunk = smoothstep(0.0, 1.0, saturate(0.5 + 0.9 * damp + 0.7 * (level - 0.5)));
    const float patches = lerp(lerp(0.5, 1.45, drunk), 1.0, 0.45 * high) * (1.0 - 0.6 * relief);
    const float soil = lerp(0.5, 1.0, saturate(strongest * 2.5));
    const float nv = max(dot(n, view), 1.0e-3);
    const float above = saturate((nv - 0.65) / 0.25);
    // seen from above a narrow darker rim of soaked soil marks the waterline
    const float waterline = saturate((level - bar + 0.035) / 0.035) * flat * (1.0 - high) * (1.0 - puddle) * above;
    const float lying = lerp(0.55, 1.0, facing * facing) * (1.0 + 0.2 * soaked + 0.45 * waterline);
    const float soak = saturate(WetLook.x * wet * patches * soil * lying);
    // Little light comes back up through standing water, which shows along the ground; from above the sky it mirrors
    // makes up for it, so a puddle is no dark stain there.
    const float close = lerp(1.0, 0.45, saturate((distance - 100.0) / 250.0));
    const float swallowed = lerp(0.1, 0.36, depth) * lerp(1.0, 0.6, above);
    const float dark = 1.0 - (1.0 - soak) * (1.0 - puddle * swallowed * close);
    // The colour's stronger parts keep more of their light than its weaker ones; a grey stays grey.
    const float deepen = saturate(WetLook.y * patches) * wet * lerp(0.6, 1.0, facing);
    const float3 share = pow(saturate(colour / max(strongest, 1.0e-3) + 1.0e-3), deepen);
    const float least = min(share.r, min(share.g, share.b));
    // `least` is what blending can take from every part alike; what the stronger parts keep over it is added back
    add += colour * (share - least) * (1.0 - dark) * ground * keep;
    keep *= lerp(1.0, (1.0 - dark) * least, ground);

    // Water fills the ground's own relief: under it the ripples and clods hardly show.
    const float levelled = lerp(1.0, 1.0 / (1.0 + relief), 0.8 * puddle * depth * ground);
    add += colour * max(levelled - 1.0, 0.0) * keep;
    keep *= min(levelled, 1.0);

    const float grey = OvercastSky();
    // Clouds hide most of the sun while it rains; it comes back over the wet ground after.
    const float3 sun = SunColor.rgb * 2.5 * (1.0 - 0.93 * saturate(raining * 1.4));
    const float3 h = normalize(Sun.xyz + view);
    const float sunF = 0.02 + 0.98 * pow(1.0 - saturate(dot(view, h)), 5.0);

    // The soft sheen of rough wet ground: a broad highlight towards the sun, which the sunny sides of the ground's own
    // ripples and clods catch and the wettest stretches show most, and a trace of sky towards the horizon.
    const float a2 = 0.5 * 0.5 * 0.5 * 0.5;
    const float nh = saturate(dot(n, h));
    const float broad = a2 / (kPi * pow(nh * nh * (a2 - 1.0) + 1.0, 2.0));
    const float3 dim = SunColor.rgb * 2.5 * (1.0 - 0.6 * saturate(raining * 1.4)); // a broad glow comes through clouds
    const float3 sheen = dim * min(2.5 * broad * sunF * saturate(dot(n, Sun.xyz)) / (4.0 * nv), 0.16) +
                         grey * min(0.3 * pow(1.0 - nv, 5.0), 0.06);
    const float caught = saturate(0.5 + 2.5 * relief) * lerp(0.3, 1.0, drunk);
    spec += sheen * WetLook.z * wet * facing * caught * (1.0 - 0.7 * green) * (1.0 - puddle) * ground;

    [branch] if (puddle > 0.0) {
        float roughness;
        const float rings = saturate((40.0 - distance) / 15.0) * saturate(raining * 4.0); // none once the rain is over
        const float3 water = RainyWaterNormal(p.xz, rings, roughness);
        const float wv = max(dot(water, view), 1.0e-3);
        const float3 reflected = reflect(-view, water);
        // An overcast sky with softly lighter and darker clouds in it. The mirror is stronger from above and weaker
        // along the ground than still water's, so a puddle reads as water in the usual view and no far one as a white
        // sheet. On dark or shaded ground it is weaker still, or the puddle would seem to glow.
        const float clouds = 1.0 + lerp(0.3, 0.65, above) * SnowGradientNoise(p.xz / 6.0 + reflected.xz * 1.5 + 3.0);
        const float3 sky = lerp(SkyTint.rgb * DayTint.rgb, grey * float3(0.9, 0.98, 1.1), 0.85) * clouds;
        const float mirror = lerp(0.21, 0.32, pow(1.0 - wv, 3.0)) * lerp(0.6, 1.0, depth) * close *
                             lerp(0.22, 1.0, saturate(strongest * 3.0));
        // The sun in the water once the rain is over: a soft bright patch that levels off well below white. A sharp
        // highlight on the slow swell would break up into hard white shapes. Dark ground mutes it, as it does the
        // mirror.
        const float broken = max(roughness, 0.25);
        const float s2 = broken * broken * broken * broken;
        const float wh = saturate(dot(water, h));
        const float lobe = s2 / (kPi * pow(wh * wh * (s2 - 1.0) + 1.0, 2.0));
        const float bright = lobe * sunF * saturate(dot(water, Sun.xyz)) / (4.0 * wv);
        const float3 glint = sun * bright / (1.0 + 6.0 * bright) * saturate(strongest * 1.6);
        spec += (sky * mirror + glint * saturate((260.0 - distance) / 110.0)) * puddle * wet;
    }
}

// How far the surface at `pixel` strays from a line through the two points two and four pixels off one way.
float BendTowards(int2 pixel, int2 way, float3 p, int2 first, int2 last)
{
    const int2 a = clamp(pixel + way * 2, first, last);
    const int2 b = clamp(pixel + way * 4, first, last);
    const float3 near = ScenePosition(a, SceneDepth.Load(int3(a, 0)));
    const float3 far = ScenePosition(b, SceneDepth.Load(int3(b, 0)));
    return length(near * 2.0 - far - p) / (length(far - p) + 1.0e-4);
}

// How far the depth strays from a plane around `pixel` (two pixels each way), against the span it is measured over,
// the smaller of the two axes: near 0 on ground and hulls, high on cut-out foliage whose depth jumps between needles.
float FoliageAt(int2 pixel, float3 p, int2 last)
{
    const int2 first = int2(ViewRect.xy);
    const int2 l = clamp(pixel - int2(2, 0), first, last);
    const int2 r = clamp(pixel + int2(2, 0), first, last);
    const int2 u = clamp(pixel - int2(0, 2), first, last);
    const int2 d = clamp(pixel + int2(0, 2), first, last);
    const float3 left = ScenePosition(l, SceneDepth.Load(int3(l, 0)));
    const float3 right = ScenePosition(r, SceneDepth.Load(int3(r, 0)));
    const float3 up = ScenePosition(u, SceneDepth.Load(int3(u, 0)));
    const float3 down = ScenePosition(d, SceneDepth.Load(int3(d, 0)));
    const float bendX = length((left + right) * 0.5 - p) / (length(right - left) + 1.0e-4);
    const float bendY = length((up + down) * 0.5 - p) / (length(down - up) + 1.0e-4);
    const float bend = min(bendX, bendY);
    [branch] if (bend <= 0.15) {
        return 0.0;
    }
    // The outline of a rock or a hull jumps too, and so does the ground just behind it, but there the surface goes on
    // smoothly to one side; between needles it does so to none.
    const float side = min(BendTowards(pixel, int2(-1, 0), p, first, last), BendTowards(pixel, int2(1, 0), p, first, last));
    const float level = min(BendTowards(pixel, int2(0, -1), p, first, last), BendTowards(pixel, int2(0, 1), p, first, last));
    return saturate((bend - 0.15) / 0.25) * saturate((max(side, level) - 0.12) / 0.2);
}

// The slope the depth shows at a pixel, from the nearer of each pair of neighbours, turned to look up.
float3 DepthNormal(int2 pixel, float depth, float3 p, int2 low, int2 last)
{
    const int2 left = int2(max(pixel.x - 1, low.x), pixel.y);
    const int2 right = int2(min(pixel.x + 1, last.x), pixel.y);
    const int2 up = int2(pixel.x, max(pixel.y - 1, low.y));
    const int2 down = int2(pixel.x, min(pixel.y + 1, last.y));
    const float dl = SceneDepth.Load(int3(left, 0));
    const float dr = SceneDepth.Load(int3(right, 0));
    const float du = SceneDepth.Load(int3(up, 0));
    const float dd = SceneDepth.Load(int3(down, 0));
    const float3 px = abs(dr - depth) < abs(dl - depth) ? ScenePosition(right, dr) - p : p - ScenePosition(left, dl);
    const float3 py = abs(dd - depth) < abs(du - depth) ? ScenePosition(down, dd) - p : p - ScenePosition(up, du);
    const float3 n = normalize(cross(py, px));
    return n.y < 0.0 ? -n : n;
}

// The slope of a unit, tree or rock averaged over about a third of a world unit round the pixel: snow rounds a corner,
// and lies across the large flat faces of a simple model instead of on some of them whole. An outline's own pixels,
// whose slope the depth can't tell, go by the surface beside them.
float3 RoundedNormal(int2 pixel, float depth, float3 p, float3 n, int2 low, int2 last)
{
    const float across = length(ScenePosition(pixel + int2(1, 0), depth) - p); // the size of a pixel there
    const float reach = clamp(0.35 / max(across, 1.0e-4), 2.0, 16.0);
    static const float2 kRound[12] = {float2(1.0, 0.1), float2(0.42, 0.91), float2(-0.58, 0.82),
                                      float2(-1.0, -0.1), float2(-0.42, -0.91), float2(0.58, -0.82),
                                      float2(0.44, 0.33), float2(-0.07, 0.55), float2(-0.51, 0.21),
                                      float2(-0.44, -0.33), float2(0.07, -0.55), float2(0.51, -0.21)};
    float3 sum = n * 0.5;
    [unroll] for (int k = 0; k < 12; ++k) {
        const int2 at = clamp(pixel + int2(round(kRound[k] * reach)), low, last);
        const float there = SceneDepth.Load(int3(at, 0));
        const float3 q = ScenePosition(at, there);
        [branch] if (length(q - p) < reach * across * 2.5 && q.y - FieldHeightAt(q.xz) > 0.1) {
            sum += DepthNormal(at, there, q, low, last);
        }
    }
    return normalize(sum);
}

[numthreads(8, 8, 1)]
void SurfaceCS(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= (uint)ViewRect.z || id.y >= (uint)ViewRect.w) {
        return;
    }
    const int2 pixel = int2(ViewRect.xy) + int2(id.xy);
    const int2 last = int2(ViewRect.xy + ViewRect.zw) - 1;
    const float depth = SceneDepth.Load(int3(pixel, 0));
    const bool sky = depth <= 0.0 || depth >= 1.0;

    float3 add = 0.0;
    float keep = 1.0;
    float3 spec = 0.0; // light the wet surface reflects, added after the layers
    const float wet = SunColor.w;
    const float snow = Ambient.w;
    if (!sky) {
        const float3 p = ScenePosition(pixel, depth);
        float3 n = DepthNormal(pixel, depth, p, int2(ViewRect.xy), last);
        const bool inside = p.x >= 0.0 && p.z >= 0.0 && p.x <= Grid.x - 1.0 && p.z <= Grid.y - 1.0;
        // Ground is what lies in a band over the heightfield. Near the eye the terrain follows the heightfield closely
        // (tessellated relief and snow move it by under 0.3), so the band is narrow there and a factory's low deck
        // counts as a unit top; farther out the coarser terrain mesh strays further from the heightfield.
        const float bandFar = saturate((length(Eye.xyz - p) - 60.0) / 190.0);
        const float ground = inside
          ? saturate(1.0 - (p.y - FieldHeightAt(p.xz) - lerp(0.2, 0.4, bandFar)) / lerp(0.4, 2.0, bandFar))
          : 1.0;
        // Ground takes its slope from the heightfield (smooth across the terrain mesh's triangles, which the depth
        // shows as facets); units keep the depth's.
        const float4 fieldInfo = inside ? FieldInfoAt(p.xz) : float4(0.0, 1.0, 0.0, 0.0);
        if (inside) {
            n = normalize(lerp(n, fieldInfo.xyz, ground));
        }
        const float facing = saturate(n.y);
        // Water (the sea, lakes) is drawn after this pass, and shows the bed through it: nothing below its surface.
        const bool dry = p.y < Box.x + 0.05;
        const float3 view = normalize(Eye.xyz - p);
        const float distance = length(Eye.xyz - p);

        if (wet > 0.0 && !dry) {
            const float raining = MapAmbience.w;
            float puddle = 0.0;
            // Painted metal hardly soaks up water: a unit darkens a little and takes a gloss.
            Layer(add, keep, 0.0, wet * 0.1 * facing * (1.0 - ground));
            [branch] if (ground < 1.0) {
                spec += WetHullLight(p, n, view, distance, wet, raining) * facing * facing * (1.0 - ground);
            }
            [branch] if (ground > 0.0) {
                WetGround(pixel, p, n, fieldInfo.w, view, distance, wet, raining, ground, add, keep, spec, puddle);
            }

            // While rain falls (MapAmbience.w), near the camera: water runs down the sides of units and buildings in
            // thin streams, and drops burst into small faint rings on the puddles.
            [branch] if (raining > 0.0 && distance < 70.0) {
                const float grey = OvercastSky();
                const float side = (1.0 - ground) * saturate((0.8 - facing) / 0.3) * saturate((70.0 - distance) / 40.0);
                [branch] if (side > 0.01) {
                    // Columns across the face, some of them with a stream: each drop runs down at its own pace and
                    // leaves a trail that thins out above it.
                    const float2 level = float2(-n.z, n.x);
                    const float along = dot(p.xz, level / max(length(level), 1.0e-3)) / 0.12;
                    const float column = floor(along);
                    const float3 r = Hash3((uint)(int)column * 2654435761u);
                    const float wobble = (Noise2(float2(column * 7.3, p.y / 0.35)) - 0.5) * 0.5;
                    const float thin = saturate(1.0 - abs(frac(along) - 0.5 - wobble) / 0.25);
                    const float run = frac(p.y / (1.2 + r.y) + Fall.w * (0.5 + r.z * 0.7) + r.x * 7.0);
                    const float stream = thin * pow(1.0 - run, 3.0) * step(1.0 - 0.6 * raining, r.x) * side;
                    Layer(add, keep, 0.0, stream * 0.12);
                    spec += grey * stream * 0.22 * wet;
                }
                const float open = puddle * saturate((45.0 - distance) / 15.0);
                [branch] if (open > 0.01) {
                    const float2 at = p.xz / 0.7;
                    const int2 cell = int2(floor(at));
                    const float3 r = Hash3((uint)(cell.x * 73856093) ^ (uint)(cell.y * 19349663));
                    const float phase = Fall.w * (3.0 + r.z * 2.0) + r.x * 5.0;
                    const float cycle = floor(phase);
                    const float3 q = Hash3((uint)(cell.x * 83492791) ^ (uint)(cell.y * 2654435761u) ^ (uint)cycle * 131u);
                    if (q.z < 0.5 * raining) {
                        // a crown that opens and thins out within a fraction of a second
                        const float age = phase - cycle;
                        const float d = length(frac(at) - (0.2 + q.xy * 0.6)) * 0.7;
                        const float ring = saturate(1.0 - abs(d - age * 0.16) / 0.04) * (1.0 - age) * (1.0 - age);
                        spec += grey * ring * 0.3 * open * wet;
                    }
                }
            }
        }
        // Snow on what the ground's own snow pass (TWeatherSnow) does not cover: units, the land outside the map, and
        // the ground too when that pass is not there (Box.y 0). The ground pass's drift and melt line at the same place,
        // so a unit carries snow only where the ground beside it does. A unit melts as sunlit ground does (the ground
        // pass thaws sunlit ground a little first), so its top never keeps snow after the ground next to it is bare. On
        // units it covers only what faces nearly straight up (roofs, decks, tops), more of them as the snow deepens.
        // Foliage near the ground (a far pine's crown lies inside the ground band) is still a tree: the ground pass
        // paints only the terrain, so those pixels get their snow here. Smooth terrain measures near 0.
        const float foliageHere = snow > 0.0 && !dry ? FoliageAt(pixel, p, last) : 0.0;
        const float groundDrawn = inside ? ground * (1.0 - foliageHere) * Box.y : 0.0;
        if (snow > 0.0 && !dry && groundDrawn < 1.0) {
            const float drift = SnowDrift(p.xz);
            const float onUnit = max(1.0 - ground, foliageHere);
            float lies = facing;
            [branch] if (inside && onUnit > 0.05 && foliageHere < 0.95) {
                n = normalize(lerp(n, RoundedNormal(pixel, depth, p, n, int2(ViewRect.xy), last), onUnit * (1.0 - foliageHere)));
                // a ragged edge: the snow breaks off here and there before the slope does
                lies = saturate(n.y) + (Noise2(p.xz / 0.4 + p.y * 1.3) * 0.6 + Noise2(p.xz / 0.13 - p.y * 2.1) * 0.4 - 0.5) * 0.24 * onUnit;
            }
            const float edge = lerp(lerp(1.12, 0.5, snow), lerp(1.0, 0.5, snow), onUnit) + (drift - 0.5) * 0.18;
            const float melt = 1.0 - snow;
            // the ground's bare bank just above the water (Box.x), as the ground pass leaves it; units keep theirs
            const float shore = saturate(1.0 - (p.y - Box.x - 0.05) / 1.2) * (1.0 - onUnit);
            const float patches = saturate((drift * 0.85 + 0.3 - melt * 1.15 - 0.12 * melt * onUnit - shore * 1.3) / 0.2);
            // Trees: needles give no clean upward faces, so on foliage the snow follows the upward share of the
            // surface and clumps along the branches (a world-space noise), more of them as the snow deepens; the sides
            // and undersides stay dark green.
            const float foliage = foliageHere;
            const float clumps = Noise2(p.xz / 0.55 + p.y * 1.7) * 0.6 + Noise2(p.xz / 0.21 - p.y * 2.3 + 5.0) * 0.4;
            const float branchEdge = lerp(0.72, 0.4, snow) + (drift - 0.5) * 0.12;
            const float onBranch = saturate((facing * 0.35 + clumps * 0.65 - branchEdge) / 0.1);
            const float cover = lerp(saturate((lies - edge) / lerp(0.08, 0.24, onUnit)), onBranch, foliage) * patches * (1.0 - groundDrawn);
            // Lit as the ground pass (TWeatherSnow) lights snow, from the map's own light and shadow fill, against the
            // light level ground gets in the open sun: a sunlit roof is as white as the snow beside it, one in a taller
            // unit's shadow as blue-grey as shaded ground snow. Written as what the HDR pass's curve turns into that
            // colour (Box.z).
            const float wrap = lerp(0.1, 0.25, saturate(1.0 - distance / 140.0));
            const float3 sky = MapAmbience.rgb * float3(0.86, 0.93, 1.07);
            // a tree's crown inside the ground band reads its own shadow, as a unit does
            const float sunSeen = lerp(MeshSunSeen(p, n), 1.0, ground * (1.0 - foliageHere));
            const float lit = saturate((dot(n, Sun.xyz) + wrap) / (1.0 + wrap));
            float3 light = MapSun.rgb * lit * sunSeen + sky;
            light = MapSun.w * light + ShadowParams.yzw * (1.0 - light);
            const float openLit = saturate((Sun.y + wrap) / (1.0 + wrap));
            float3 openSun = MapSun.rgb * openLit + sky;
            openSun = MapSun.w * openSun + ShadowParams.yzw * (1.0 - openSun); // the fill too, as the light above
            const float3 relative = min(light / max(openSun, 0.05), 1.15);
            const float3 snowLight = WeatherSnowDisplay(float3(0.9, 0.92, 0.95) * relative * DayTint.rgb, Box.z);
            Layer(add, keep, snowLight, cover);
        }
        // A cold haze while it snows: the air in front of far land, growing with the distance, so the strategic view
        // reads as a winter day and not as a painted floor.
        if (snow > 0.0) {
            const float3 cold = lerp(dot(SkyTint.rgb, float3(0.3, 0.59, 0.11)), SkyTint.rgb, 0.35) * float3(0.9, 0.96, 1.08);
            // only past the first 300 units, so a camera high over the battlefield keeps its contrast and the far edge hazes
            const float haze = (1.0 - exp(-max(distance - 300.0, 0.0) / 900.0)) * 0.15 * snow;
            Layer(add, keep, saturate(cold * 1.2 + 0.12), haze);
        }
    }
    // The rain's dimmer light and the lightning's flash, over everything, sky included.
    Layer(add, keep, 0.0, SkyTint.w);
    Layer(add, keep, 1.0, Sun.w * 0.35);

    const float opacity = 1.0 - keep;
    const float3 colour = opacity > 1.0e-4 ? add / opacity : 0.0;
    // The blended colour is kept to 0..1; what lies above (snow written for the HDR curve at a low exposure) goes to
    // the added light, so the two draws still sum to it.
    const float3 blended = saturate(colour);
    spec += (colour - blended) * opacity;
    const uint index = id.y * (uint)ViewRect.z + id.x;
    SurfaceOut[index * 2] = PackColor(float4(blended, opacity));
    // The added light, in halves (0 to 2): the composite's second draw adds it.
    SurfaceOut[index * 2 + 1] = PackColor(float4(saturate(spec * 0.5), 1.0));
}

// After the water: where a pixel's view ray meets the water's surface (Box.x) before the scene behind it, the rain's
// ripples and glitter on it, as added light only.
[numthreads(8, 8, 1)]
void WaterRainCS(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= (uint)ViewRect.z || id.y >= (uint)ViewRect.w) {
        return;
    }
    const int2 pixel = int2(ViewRect.xy) + int2(id.xy);
    const float depth = SceneDepth.Load(int3(pixel, 0));
    const bool sky = depth <= 0.0 || depth >= 1.0;
    const float3 target = ScenePosition(pixel, sky ? 0.5 : depth);
    const float3 dir = normalize(target - Eye.xyz);
    float3 light = 0.0;
    if (Box.x > -1.0e8 && dir.y < -1.0e-4 && Eye.y > Box.x) {
        const float tWater = (Box.x - Eye.y) / dir.y;
        if (sky || tWater < length(target - Eye.xyz)) {
            const float3 p = Eye.xyz + dir * tWater;
            const float distance = tWater;
            float roughness;
            const float3 n = RainyWaterNormal(p.xz, saturate((40.0 - distance) / 15.0), roughness);
            const float3 flat = WaterReflection(float3(0.0, 1.0, 0.0), -dir);
            // Only what the rain adds over the calm surface the water shader drew (its own reflection stays).
            light = max(WaterReflection(n, -dir) - flat, 0.0) * SunColor.w * saturate((900.0 - distance) / 400.0);
        }
    }
    const uint index = id.y * (uint)ViewRect.z + id.x;
    SurfaceOut[index * 2] = 0u;
    SurfaceOut[index * 2 + 1] = PackColor(float4(saturate(light * 0.5), 1.0));
}

float4 SurfaceCompositeVS(uint vertexId : SV_VertexID) : SV_Position
{
    const float2 corner = float2((vertexId << 1) & 2, vertexId & 2);
    return float4(corner * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
}

float4 SurfaceCompositePS(float4 position : SV_Position) : SV_Target
{
    const int2 local = clamp(int2(floor(position.xy) - ViewRect.xy), int2(0, 0), int2(ViewRect.zw) - 1);
    const float4 c = UnpackColor(SurfaceIn[(local.y * (uint)ViewRect.z + local.x) * 2]);
    if (c.a <= 0.0) {
        discard;
    }
    return c;
}

// The second draw, additive: the reflected light.
float4 SurfaceSpecularPS(float4 position : SV_Position) : SV_Target
{
    const int2 local = clamp(int2(floor(position.xy) - ViewRect.xy), int2(0, 0), int2(ViewRect.zw) - 1);
    const float3 light = UnpackColor(SurfaceIn[(local.y * (uint)ViewRect.z + local.x) * 2 + 1]).rgb * 2.0;
    if (max(light.r, max(light.g, light.b)) <= 0.0) {
        discard;
    }
    return float4(light, 1.0);
}
)hlsl";
} // namespace moho
