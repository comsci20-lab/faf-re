// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

// Added in our engine implementation.
//
// HLSL for `ren_Grass` (GrassCover): tufts of grass blades near the camera, one instanced draw whose instance list a
// compute pass builds each frame.
//
// `GrassClearCS` sets the draw's arguments to no tufts. `GrassCullCS` runs once per cell of a square of world cells
// round the camera (the cells stay with the ground as the camera moves). A cell keeps a tuft when its foot, on the
// sim's heightfield, is in view, is the ground the frame drew there (not a unit or building in front of it, so the
// grass stays out from under what stands on it), lies above the water and on gentle ground, and the lit ground under
// it reads as grass by its colour; then it appends the tuft with that colour. `GrassVS`/`GrassPS` draw each tuft as a
// few bent blades, coloured from the ground under them (darker at the root, lighter toward the tip), swaying in the
// wind; they test and write depth and leave alpha (the glow amount and the water mask) alone.
//
// The scene depth is the depth target bound when the dispatch runs (t6, Vulkan binding 10); the frame so far is a
// copy of the colour target (t4).
//
// Decals (resource markers, pads, scorch marks) keep the ground bare: `GrassDecalMaskCS` compares copies of the frame
// taken just before and just after the terrain's decals draw, before any light falls on it, and marks at half
// resolution where they differ; the cull keeps no tuft on a mark and fewer within a few pixels of one.
//
// Past the tufts (too small on screen to read, or the camera above their reach) `GrassCarpetCS` shades the grassy
// ground itself as the meadow the tufts make near by: the same lush and dry patches, and a grain of clumps that fades
// where it would be smaller than a few pixels. It writes a colour factor per 2x2 pixels (0..1, packed), and
// `GrassCarpetVS`/`GrassCarpetPS` multiply the frame by it.

namespace moho
{
  inline constexpr char kGrassCoverShaderSource[] = R"hlsl(
cbuffer GrassConstants : register(b0)
{
    row_major float4x4 InverseViewProjection; // without the camera's position: world = p.xyz / p.w + Eye.xyz
    row_major float4x4 ViewProjection;        // world to clip
    float4 ViewRect;   // origin and size of the view, in target pixels
    float4 Eye;        // camera position, then pixels per world unit at distance 1
    float4 Grid;       // first cell's x and z (in cells), cells a side, a cell's size in world units
    float4 Field;      // the heightfield copy's samples across and down, water level (very low without water), tuft capacity
    float4 Tuft;       // tallest tuft (world units), density (0..1 of the cells), reach (camera distance), time (s)
    float4 Wind;       // wind direction x and z, sway strength, smallest tuft height in pixels before it fades out
    float4 Look;       // 1: tufts drawn magenta (ren_GrassDebug); this ring's inner and outer radius, its number
                       // (GrassCarpetCS: y the carpet's strength)
    float4 Rings;      // the nearest ring's cell size (each further ring doubles it), the outermost ring's radius,
                       // 1 when DecalMask holds this frame's decals, world units between TerrainHeights' samples
    float4 Strata;     // 1 when StratumMaskA/B hold the map's layer masks, the map's width and depth in world units,
                       // the strata the shader reads through saturate(2m - 1) (bit k: stratum k + 1)
    float4 Layers[3];  // how much each layer is grass: the lower layer, then strata 1-8 (1 a plant layer, 0 rock,
                       // sand, dirt and the like, -1 a layer its name doesn't tell: the lit colour decides there);
                       // Layers[2].y: 1 when the eighth stratum is a layer (the 1xx and 2xx shaders read it as roughness);
                       // Layers[2].z: 1 when StratumMaskB holds the second mask (strata 5-8 are empty without it)
    float4 Sun;        // the map's sun direction (towards it), then 1 when stones and ice shards are drawn
};

struct GrassTuft
{
    float3 foot;   // world position of the tuft's root
    float height;  // world units
    float3 colour; // the lit ground under it
    float seed;    // 0..1, the tuft's own turn and lean
};

RWByteAddressBuffer GrassArgs : register(u1);
RWStructuredBuffer<GrassTuft> GrassOut : register(u0);
RWStructuredBuffer<float> DecalMaskOut : register(u0);
StructuredBuffer<GrassTuft> GrassTufts : register(t0);
StructuredBuffer<uint> TerrainHeights : register(t1); // two 16-bit samples per element, row by row
StructuredBuffer<float> DecalMask : register(t2);     // GrassDecalMaskCS's marks, half resolution, row by row
RWStructuredBuffer<uint> CarpetOut : register(u0);    // GrassCarpetCS: a colour factor per pixel, RGBA8 packed
StructuredBuffer<uint> Carpet : register(t0);         // GrassCarpetPS: the same factors
Texture2D<float4> SceneColour : register(t4);
Texture2D<float4> AfterDecals : register(t5);
Texture2D<float4> StratumMaskA : register(t5); // GrassCullCS: strata 1-4 in red, green, blue, alpha
#ifdef __spirv__
[[vk::binding(12, 0)]]
#endif
Texture2D<float4> StratumMaskB : register(t8); // strata 5-8
#ifdef __spirv__
[[vk::binding(10, 0)]]
#endif
Texture2D<float> SceneDepth : register(t6);

// The blades of one tuft, the triangles of one blade (a lower quad, an upper quad, the tip), and its vertices.
#define GRASS_BLADES 6
#define GRASS_BLADE_VERTS 15

float GrassHash(float2 p)
{
    p = frac(p * float2(0.1031, 0.1030));
    p += dot(p, p.yx + 33.33);
    return frac((p.x + p.y) * p.x);
}

// Smooth value noise over the ground (0..1), for the meadow's patches.
float GrassPatchNoise(float2 p)
{
    const float2 i = floor(p);
    const float2 f = p - i;
    const float2 u = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(GrassHash(i), GrassHash(i + float2(1, 0)), u.x),
                lerp(GrassHash(i + float2(0, 1)), GrassHash(i + float2(1, 1)), u.x), u.y);
}

// The sim's heightfield, every Rings.w-th sample (one per world unit at 1), raw heights in 1/128 units.
float GrassFieldHeight(int2 cell)
{
    cell = clamp(cell, int2(0, 0), int2(Field.xy) - 1);
    const uint index = (uint)cell.y * (uint)Field.x + (uint)cell.x;
    const uint pair = TerrainHeights[index >> 1];
    return (float)(((index & 1) != 0) ? (pair >> 16) : (pair & 0xFFFF)) * 0.0078125;
}

float GrassFieldHeightAt(float2 world)
{
    const float2 xz = world / Rings.w;
    const float2 base = floor(xz);
    const float2 f = xz - base;
    const int2 c = int2(base);
    return lerp(lerp(GrassFieldHeight(c), GrassFieldHeight(c + int2(1, 0)), f.x),
                lerp(GrassFieldHeight(c + int2(0, 1)), GrassFieldHeight(c + int2(1, 1)), f.x), f.y);
}

float3 GrassWorldAt(int2 pixel, float depth)
{
    const float2 local = (float2(pixel) + 0.5 - ViewRect.xy) / ViewRect.zw;
    const float4 world = mul(float4(local.x * 2.0 - 1.0, 1.0 - local.y * 2.0, depth, 1.0), InverseViewProjection);
    return world.xyz / world.w + Eye.xyz;
}

// How much the lit ground colour reads as grass: green to yellow-green, not grey, white (snow), black or blue.
float GrassLikeness(float3 c)
{
    const float high = max(c.r, max(c.g, c.b));
    const float low = min(c.r, min(c.g, c.b));
    if (high <= 0.015) {
        return 0.0;
    }
    const float saturation = (high - low) / high;
    // green must lead blue and not trail red by much: grass runs from yellow-green to blue-green
    const float green = saturate((c.g - c.b) / (high * 0.18)) * saturate((c.g - c.r * 0.8) / (high * 0.12));
    return green * saturate((saturation - 0.12) / 0.12);
}

// How much the lit ground reads as snow: bright and grey, or blue over green (snow in shade is blue-grey).
float GrassSnowLikeness(float3 c)
{
    const float high = max(c.r, max(c.g, c.b));
    const float low = min(c.r, min(c.g, c.b));
    if (high <= 0.25) {
        return 0.0;
    }
    const float saturation = (high - low) / high;
    const float grey = saturate((0.2 - saturation) / 0.1) * saturate((high - 0.45) / 0.15);
    const float blue = saturate((c.b - c.g) / (high * 0.06));
    return max(grey, blue);
}

// How much the lit ground reads as bare earth or rock, where stones lie: not green, not snow, neither black nor
// strongly coloured (sand and dirt are dull, rock grey).
float GrassStoneLikeness(float3 c)
{
    const float high = max(c.r, max(c.g, c.b));
    const float low = min(c.r, min(c.g, c.b));
    if (high <= 0.04) {
        return 0.0;
    }
    return saturate((0.55 - (high - low) / high) / 0.25) * saturate((high - 0.06) / 0.08);
}

float4 GrassMaskAt(Texture2D<float4> mask, float2 uv)
{
    uint width;
    uint height;
    mask.GetDimensions(width, height);
    const float2 p = uv * float2(width, height) - 0.5;
    const int2 base = int2(floor(p));
    const float2 f = p - floor(p);
    const int2 top = int2(width, height) - 1;
    const float4 a = mask.Load(int3(clamp(base, int2(0, 0), top), 0));
    const float4 b = mask.Load(int3(clamp(base + int2(1, 0), int2(0, 0), top), 0));
    const float4 c = mask.Load(int3(clamp(base + int2(0, 1), int2(0, 0), top), 0));
    const float4 d = mask.Load(int3(clamp(base + int2(1, 1), int2(0, 0), top), 0));
    return lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y);
}

// How much the ground at xz is grass, from the map's layers and not the light on them, so a shadow passing over a
// meadow takes no grass away: each layer covers the ones under it by its mask, as the terrain blends them. A layer
// whose name doesn't tell (Layers -1) asks the lit colour, as the whole map did before.
// `rock`: the share of layers that are rock (Layers 0), where GrassCullCS lays stones whatever the colour.
float GrassMaterial(float2 xz, float3 colour, out float rock)
{
    const float2 uv = saturate(xz / max(Strata.yz, 1.0));
    const float4 a = GrassMaskAt(StratumMaskA, uv);
    const float4 b = Layers[2].z > 0.5 ? GrassMaskAt(StratumMaskB, uv) : float4(0.0, 0.0, 0.0, 0.0);
    float masks[8] = {a.r, a.g, a.b, a.a, b.r, b.g, b.b, b.a};
    // as the map's terrain shader reads them (TERRAIN_RemappedStrata)
    const uint remapped = (uint)Strata.w;
    [unroll] for (int s = 0; s < 8; ++s) {
        masks[s] = ((remapped >> (uint)s) & 1u) != 0u ? saturate(masks[s] * 2.0 - 1.0) : saturate(masks[s]);
    }
    if (Layers[2].y < 0.5) {
        masks[7] = 0.0;
    }
    float left = 1.0;
    float known = 0.0;
    float unknown = 0.0;
    rock = 0.0;
    [unroll] for (int i = 7; i >= -1; --i) {
        const float weight = (i >= 0 ? masks[max(i, 0)] : 1.0) * left;
        const uint k = (uint)(i + 1);
        const float grass = Layers[k >> 2][k & 3];
        if (grass < 0.0) {
            unknown += weight;
        } else {
            known += weight * grass;
            rock += grass < 0.5 ? weight : 0.0;
        }
        if (i >= 0) {
            left *= 1.0 - masks[i];
        }
    }
    return saturate(known * (1.0 - GrassSnowLikeness(colour)) + unknown * GrassLikeness(colour));
}

float GrassMaterial(float2 xz, float3 colour)
{
    float rock;
    return GrassMaterial(xz, colour, rock);
}

// One mark per 2x2 pixels of the view: how much the decals changed the ground there (the cull looks a few pixels
// round a tuft's foot, which keeps a margin).
[numthreads(8, 8, 1)]
void GrassDecalMaskCS(uint3 id : SV_DispatchThreadID)
{
    const uint2 size = (uint2(ViewRect.zw) + 1) / 2;
    if (id.x >= size.x || id.y >= size.y) {
        return;
    }
    const int2 low = int2(ViewRect.xy);
    const int2 high = low + int2(ViewRect.zw) - 1;
    float change = 0.0;
    [unroll] for (int y = 0; y <= 1; ++y) {
        [unroll] for (int x = 0; x <= 1; ++x) {
            const int3 at = int3(clamp(low + int2(id.xy) * 2 + int2(x, y), low, high), 0);
            const float3 before = SceneColour.Load(at).rgb;
            const float3 after = AfterDecals.Load(at).rgb;
            change = max(change, length(after - before) / max(max(before.r, max(before.g, before.b)), 0.08));
        }
    }
    // Only a decal that plainly changes the ground keeps it bare (markers, pads, scorch marks); a map's painted ground
    // decals that shade the grass a little keep their grass.
    DecalMaskOut[id.y * size.x + id.x] = saturate((change - 0.2) / 0.15);
}

float GrassDecalAt(int2 pixel)
{
    const int2 size = (int2(ViewRect.zw) + 1) / 2;
    const int2 cell = clamp((pixel - int2(ViewRect.xy)) / 2, int2(0, 0), size - 1);
    return DecalMask[cell.y * size.x + cell.x];
}

[numthreads(1, 1, 1)]
void GrassClearCS()
{
    GrassArgs.Store4(0, uint4(GRASS_BLADES * GRASS_BLADE_VERTS, 0u, 0u, 0u));
}

[numthreads(8, 8, 1)]
void GrassCullCS(uint3 id : SV_DispatchThreadID)
{
    const uint side = (uint)Grid.z;
    if (id.x >= side || id.y >= side) {
        return;
    }
    const float2 cell = Grid.xy + float2(id.xy);
    const float seed = GrassHash(cell);
    const float pick = GrassHash(cell + 17.31);
    if (pick >= Tuft.y) {
        return;
    }
    const float2 jitter = float2(GrassHash(cell + 3.7), GrassHash(cell + 9.2));
    const float2 xz = (cell + jitter) * Grid.w;
    if (xz.x < 1.0 || xz.y < 1.0 || xz.x > (Field.x - 2.0) * Rings.w || xz.y > (Field.y - 2.0) * Rings.w) {
        return;
    }
    // This ring's cells: between the ring inside it and its own edge, overlapping each neighbour over 30 % of the
    // inner radius, where this ring's tufts come in as the inner ring's go out (no seam where the cells double).
    const float across = length(xz - Eye.xz);
    if (across < Look.y * 0.7 || across >= Look.z) {
        return;
    }
    const float fadeIn = Look.y > 0.0 ? saturate((across - Look.y * 0.7) / (Look.y * 0.3)) : 1.0;
    const float fadeOut = Look.z < Rings.y - 0.001 ? 1.0 - saturate((across - Look.z * 0.7) / (Look.z * 0.3)) : 1.0;

    const float h = GrassFieldHeightAt(xz);
    if (h <= Field.z + 0.02) {
        return;
    }
    // gentle ground only: rock faces and cliffs stay bare
    const float dx = GrassFieldHeightAt(xz + float2(0.5, 0.0)) - GrassFieldHeightAt(xz - float2(0.5, 0.0));
    const float dz = GrassFieldHeightAt(xz + float2(0.0, 0.5)) - GrassFieldHeightAt(xz - float2(0.0, 0.5));
    const float steep = length(float2(dx, dz));
    if (steep > 0.75) {
        return;
    }

    float3 foot = float3(xz.x, h, xz.y);
    const float distance = length(foot - Eye.xyz);
    if (distance > Tuft.z) {
        return;
    }
    // a tuft whose full height covers fewer than Wind.w pixels is gone; it grows in over the next pixel and a half
    const float pixels = Tuft.x * Eye.w / max(distance, 0.001);
    const float grow = saturate((pixels - Wind.w) / 1.5);
    if (grow <= 0.0) {
        return;
    }

    const float4 clip = mul(float4(foot, 1.0), ViewProjection);
    if (clip.w <= 0.0) {
        return;
    }
    const float2 ndc = clip.xy / clip.w;
    // a little past the edges: a tuft rooted just below the view still reaches into it
    if (abs(ndc.x) > 1.02 || ndc.y < -1.08 || ndc.y > 1.02) {
        return;
    }
    const int2 pixel = int2(ViewRect.xy + float2(ndc.x * 0.5 + 0.5, 0.5 - ndc.y * 0.5) * ViewRect.zw);
    const int2 low = int2(ViewRect.xy);
    const int2 high = low + int2(ViewRect.zw) - 1;
    const int2 at = clamp(pixel, low, high);
    const float depth = SceneDepth.Load(int3(at, 0));
    const float3 seen = GrassWorldAt(at, depth);
    // The drawn ground (its mesh is coarser than the field far off) must be where the foot is: something nearer is
    // a unit, a building or a prop standing there, and the grass stays out from under it.
    const float tolerance = 0.12 + distance * 0.004;
    if (abs(length(seen - Eye.xyz) - distance) > tolerance || any(pixel != at)) {
        return;
    }
    foot.y = seen.y; // on the drawn surface

    const float3 colour = SceneColour.Load(int3(at, 0)).rgb;
    // none on a decal, fewer within a few pixels of one, so a marker keeps a clean edge from every side
    float decal = 0.0;
    if (Rings.z > 0.5) {
        decal = GrassDecalAt(at);
        [unroll] for (int k = 0; k < 4; ++k) {
            const int2 step = int2(k == 0 ? 4 : (k == 1 ? -4 : 0), k == 2 ? 4 : (k == 3 ? -4 : 0));
            decal = max(decal, GrassDecalAt(at + step) * 0.6);
        }
    }
    if (decal > 0.9) {
        return;
    }
    float rock = 0.0;
    const float grassy = (Strata.x > 0.5 ? GrassMaterial(xz, colour, rock) : GrassLikeness(colour)) * (1.0 - decal);
    // The meadow grows in clumps a few units across with thin grass and gaps between, turned off the map's grid.
    const float2 turned = float2(dot(xz, float2(0.8, 0.6)), dot(xz, float2(-0.6, 0.8)));
    const float meadow = GrassPatchNoise(turned / 2.6) * 0.7 + GrassPatchNoise(turned / 0.9 + 13.0) * 0.3;
    const float clump = saturate((meadow - 0.3) / 0.35);
    // Fewer (and, in GrassVS, wider) tufts as they shrink on screen: far meadow reads as soft clumps, not specks.
    const float lod = smoothstep(4.0, 14.0, pixels);
    // A cell the grass leaves empty may hold a stone on bare ground or, on snow, a snow-capped stone or a few ice
    // shards: far sparser than tufts, in clusters of their own (GrassVS draws them by kind).
    float kind = 0.0;
    if (pick >= Tuft.y * grassy * fadeIn * fadeOut * lerp(0.12, 1.0, clump) * lerp(0.4, 1.0, lod)) {
        if (Sun.w < 0.5) {
            return;
        }
        const float snowy = GrassSnowLikeness(colour) * (1.0 - decal);
        // bare ground by its colour, or a rock layer that doesn't look green (a rough grass texture can read as
        // rock), where the stones lie twice as thick
        rock *= 1.0 - GrassLikeness(colour);
        const float plain = (1.0 - grassy) * GrassStoneLikeness(colour);
        const float bare = max(plain, rock) * (1.0 - snowy) * (1.0 - decal);
        const float stones = saturate((GrassPatchNoise(turned / 3.3 + 41.0) - 0.4) / 0.3);
        // a few in a hundred empty cells (a tenth of a unit each), else sand, dry soil and snowed-over meadows read
        // as a scree; on snow, a third of them ice shards
        const float keep = stones * fadeIn * fadeOut * lerp(0.4, 1.0, lod);
        const float pickStone = GrassHash(cell + 29.7);
        if (pickStone < 0.04 * (1.0 + rock) * keep * bare) {
            kind = 1.0;
        } else if (pickStone < 0.05 * keep * snowy) {
            kind = GrassHash(cell + 51.3) < 0.35 ? 3.0 : 2.0;
        } else {
            return;
        }
    }
    // pebbles on bare ground the smallest, snowed stones a little larger, ice shards the tallest; a stone under the
    // smallest drawn size on screen (the tuft's own test used a full tuft's height) is left out, not a flickering speck
    const float stoneSize = (kind > 2.5 ? 1.2 : (kind > 1.5 ? 0.55 : 0.4)) * lerp(0.35, 1.1, seed * seed);
    if (kind > 0.5 && pixels * stoneSize < Wind.w) {
        return;
    }

    uint slot;
    GrassArgs.InterlockedAdd(4, 1u, slot);
    if (slot >= (uint)Field.w) {
        return;
    }
    GrassTuft tuft;
    tuft.foot = foot;
    // tallest in the middle of a clump, short in the thin grass between, lower where the ground is less grassy
    tuft.height = kind > 0.5 ? Tuft.x * grow * stoneSize
                             : Tuft.x * grow * lerp(0.55, 1.0, seed) * lerp(0.45, 1.0, clump) * lerp(0.6, 1.0, grassy);
    tuft.colour = colour;
    tuft.seed = seed + Look.w + kind * 16.0; // the ring's number in the whole part, the kind sixteen rings apart
    GrassOut[slot] = tuft;
}

struct GrassVertex
{
    float4 position : SV_Position;
    float3 colour : COLOR0;
};

// A stone or a cluster of ice shards from the tuft's vertices: each of the six blades is one wedge round the middle
// (its two sides the wedge's two corners), its four height steps the ground ring, a wider ring low down, a narrower
// one higher and the top. A stone is a lumpy boulder, shaded on its facets by the map's sun from the ground's own lit
// colour; a snow-capped one is dark rock under a ragged white cap. Ice shards are three thin tilted spikes (every
// other wedge), pale blue and brighter toward the tip.
float4 GrassStonePosition(GrassTuft tuft, float kind, uint blade, uint step, float side, out float3 colour)
{
    const float seed = tuft.seed;
    const bool ice = kind > 2.5;
    const float corner = (float)blade + (side > 0.0 ? 1.0 : 0.0);
    float angle = corner / GRASS_BLADES * 6.2831853 + seed * 6.2831853;
    const float height = tuft.height;
    float3 local;
    float3 normal;
    if (ice) {
        // shard k uses wedges 2k and 2k + 1; its foot a small triangle, its tip leaning out
        const float shard = floor((float)blade * 0.5);
        const float shardSeed = frac(seed * 9.31 + shard * 0.37);
        const float2 out2 = float2(cos(shard * 2.09 + seed * 6.28), sin(shard * 2.09 + seed * 6.28));
        const float tall = height * lerp(0.6, 1.4, shardSeed);
        const float t = (float)step / 3.0;
        const float width = height * 0.18 * (1.0 - t);
        float2 around;
        sincos(angle * 1.7 + shard, around.y, around.x);
        const float2 base = out2 * height * 0.25 * shardSeed;
        local = float3(base.x + around.x * width + out2.x * tall * 0.35 * t, tall * t,
                       base.y + around.y * width + out2.y * tall * 0.35 * t);
        normal = normalize(float3(around.x, 0.4, around.y));
    } else {
        // radius per ring: ground, the wide shoulder, the narrower top ring; a lump per corner from its own hash
        static const float kRadius[4] = {0.8, 0.9, 0.55, 0.12};
        static const float kRise[4] = {0.0, 0.5, 0.88, 1.0};
        const float lump = lerp(0.75, 1.2, GrassHash(float2(corner, seed * 31.0 + (float)step)));
        const float r = height * 0.75 * kRadius[min(step, 3u)] * lump;
        const float squash = lerp(0.7, 1.15, frac(seed * 5.7));
        float2 dir;
        sincos(angle, dir.y, dir.x);
        local = float3(dir.x * r, height * squash * kRise[min(step, 3u)], dir.y * r);
        // One normal per wedge (from its middle), so the stone shows flat facets and not a smooth dome: steep near
        // the ground, flat on top.
        float2 middle;
        sincos(((float)blade + 0.5) / GRASS_BLADES * 6.2831853 + seed * 6.2831853, middle.y, middle.x);
        const float up = lerp(0.3, 1.0, (float)step / 3.0);
        normal = normalize(float3(middle.x * (1.0 - up), up, middle.y * (1.0 - up)));
    }
    const float3 world = tuft.foot + local;
    // Lit from the ground's colour (already lit by the sun and in any shadow there): brighter on facets that face the
    // sun, darker on those turned away and at the foot.
    const float facingSun = dot(normal, normalize(Sun.xyz));
    const float shade = lerp(0.45, 1.25, saturate(facingSun * 0.6 + 0.4)) * lerp(0.7, 1.0, saturate((float)step));
    const float grey = dot(tuft.colour, float3(0.3, 0.59, 0.11));
    if (ice) {
        colour = lerp(float3(0.62, 0.78, 0.92), float3(0.92, 0.97, 1.0), (float)step / 3.0) * grey * 1.1 * shade;
    } else {
        // pebble: a little greyer and darker than the earth it lies on, so it sits in it; with snow, a capped rock
        float3 stone = lerp(grey.xxx, tuft.colour, 0.7) * 0.75 * shade;
        if (kind > 1.5) {
            // Dark rock out of the snow (snow is about three times as bright as grey rock), white only on the top
            // ring and, on some wedges, partway down: a cap with a ragged edge.
            const float rock = lerp(0.24, 0.34, frac(seed * 3.1));
            const float reach = GrassHash(float2((float)blade, seed * 17.0)) < 0.4 ? 1.0 : 2.0;
            const float cap = (float)step >= reach ? 1.0 : 0.0;
            stone = lerp(tuft.colour * rock * shade * float3(0.95, 0.97, 1.0),
                         tuft.colour * lerp(0.85, 1.05, saturate(facingSun + 0.5)), cap);
        }
        colour = stone;
    }
    colour = Look.x > 0.5 ? float3(0.0, 1.0, 1.0) : colour;
    return mul(float4(world, 1.0), ViewProjection);
}

GrassVertex GrassVS(uint vertex : SV_VertexID, uint instance : SV_InstanceID)
{
    GrassVertex result;
    result.position = float4(0.0, 0.0, -2.0, 1.0);
    result.colour = 0.0;
    if (instance >= (uint)Field.w) {
        return result; // past the list's capacity: the count can run over it, the tufts can't
    }
    GrassTuft tuft = GrassTufts[instance];
    // the ring's number and the kind (GrassCullCS): 0 a grass tuft, 1 a stone, 2 a snow-capped stone, 3 ice shards
    const float whole = floor(tuft.seed);
    const float kind = floor(whole / 16.0);
    // a tuft spreads over its cell: wider in the rings further out, where the cells are larger
    const float spread = Rings.x * exp2(whole - kind * 16.0);
    tuft.seed = frac(tuft.seed);
    const uint blade = vertex / GRASS_BLADE_VERTS;
    const uint corner = vertex % GRASS_BLADE_VERTS;

    // Triangle list: lower quad (0-5), upper quad (6-11), tip (12-14). Each corner is a height step and a side.
    static const uint kStep[GRASS_BLADE_VERTS] = {0, 0, 1, 1, 0, 1, 1, 1, 2, 2, 1, 2, 2, 2, 3};
    static const float kSide[GRASS_BLADE_VERTS] = {-1, 1, -1, -1, 1, 1, -1, 1, -1, -1, 1, 1, -1, 1, 0};
    const uint step = kStep[corner];
    const float along = (float)step / 3.0;

    if (kind > 0.5) {
        result.position = GrassStonePosition(tuft, kind, blade, step, kSide[corner], result.colour);
        return result;
    }

    const float bladeSeed = frac(tuft.seed * 7.13 + (float)blade * 0.618);
    const float turn = (tuft.seed + (float)blade / GRASS_BLADES) * 6.2831853 + bladeSeed * 1.3;
    float2 facing;
    sincos(turn, facing.y, facing.x);
    const float2 across = float2(-facing.y, facing.x);
    // Three kinds of tuft: grass; broad-leaf weeds in clusters of their own (a few wide, short leaves lying outward,
    // darker green); dry stalks, mostly in the dry patches (thin, tall and nearly straight, straw with a seed head).
    const float2 xz = tuft.foot.xz;
    const float dry = smoothstep(0.35, 0.8, GrassPatchNoise(xz * 0.25));
    const float kindPick = frac(tuft.seed * 41.3);
    const bool weed = kindPick < 0.04 + 0.4 * smoothstep(0.58, 0.72, GrassPatchNoise(xz * 0.7 + 113.0));
    const bool stalk = !weed && kindPick > 0.94 - 0.3 * dry;
    const float height = tuft.height * lerp(0.65, 1.0, bladeSeed) * (weed ? 0.55 : (stalk ? 1.35 : 1.0));
    // the blades spread from a root as wide as a third of the tuft's height (or its cell) and lean out, curving more
    // toward the tip: a bush that reads from above, not a needle
    const float2 root = facing * max(spread * 0.45, height * 0.3) * lerp(0.3, 1.0, bladeSeed) * (stalk ? 0.4 : 1.0);
    // leaning well over, so the blades show from the game's steep camera and not only as dots
    const float lean = lerp(0.3, 0.8, frac(bladeSeed * 3.7)) * height * (weed ? 1.6 : (stalk ? 0.3 : 1.0));
    float2 offset = root + facing * lean * along * along;

    // Wind: a slow gust over the ground plus the blade's own flutter; more toward the tip.
    const float gust = sin(Tuft.w * 1.3 + dot(xz, Wind.xy) * 0.9) * 0.5 + 0.5;
    const float flutter = sin(Tuft.w * 4.1 + bladeSeed * 6.28 + xz.x * 2.1);
    offset += Wind.xy * (gust * 0.8 + flutter * 0.2) * Wind.z * height * along * along;
    const float rise = height * along * (1.0 - 0.2 * along * along);

    // A blade a fifth as wide as it is tall at the root, and never under about a pixel, tapering to the tip; up to
    // 2.5 times wider as the tuft shrinks on screen (the cull pass keeps fewer of them there).
    const float distance = length(tuft.foot - Eye.xyz);
    const float pixelSize = distance / max(Eye.w, 1.0);
    const float tuftPixels = tuft.height / max(pixelSize, 1e-5);
    const float lod = smoothstep(4.0, 14.0, tuftPixels);
    const float contrast = smoothstep(2.0, 10.0, tuftPixels);
    // Flowers in a few clumps: some blades carry a white or yellow head on their top third, once a tuft is tall
    // enough on screen that a head is more than a speck; a head's top stays wide instead of tapering to a point.
    const float clump = smoothstep(0.62, 0.7, GrassPatchNoise(xz * 0.45 + 71.0));
    const float flowerSeed = frac(bladeSeed * 13.7 + tuft.seed * 5.3);
    const bool flower = !weed && !stalk && clump * contrast > 0.3 && flowerSeed < 0.3;
    // a weed's leaf is widest in its middle and rounded at the tip; a stalk's seed head is its widest part
    const float leaf = step == 1 ? 1.0 : (step == 2 ? 0.75 : 0.0);
    const float taper = (flower || stalk) && step >= 2 ? 0.55 : (weed ? leaf : 1.0 - along * 0.85);
    const float bladeWidth = height * (weed ? 0.55 : (stalk ? 0.08 : 0.2));
    const float width = max(bladeWidth, pixelSize * 1.2) * lerp(2.5, 1.0, lod) * taper;
    offset += across * width * 0.5 * kSide[corner];

    const float3 world = tuft.foot + float3(offset.x, rise, offset.y);
    result.position = mul(float4(world, 1.0), ViewProjection);
    // Dark at the root (the blades shade each other and the ground under them), the tip lit and yellower, as a
    // sunlit blade is against the ground it grows from; each blade a little lighter or darker than its neighbours.
    // A tuft only a few pixels tall keeps the ground's own colour (else its bright tip is a speck and the meadow
    // turns to noise from a player's height); the root's shade and the tip's light come in as it grows on screen.
    const float lift = along * along * (3.0 - 2.0 * along);
    const float shade = lerp(1.0, lerp(0.3, 1.9, lift) * lerp(0.8, 1.2, bladeSeed), contrast);
    // the tips more saturated and yellower than the ground: the lit blade, not the soil between
    const float grey = dot(tuft.colour, float3(0.3, 0.59, 0.11));
    const float3 vivid = max(lerp(grey.xxx, tuft.colour, 1.0 + 0.7 * lift * contrast), 0.0);
    const float3 tint = lerp(1.0, lerp(float3(0.95, 1.0, 0.92), float3(1.15, 1.1, 0.7), lift), contrast);
    // Meadow patches a few units across, drier and yellower or lusher and darker than the ground's colour: broad
    // enough to read from the play view as a meadow and not as noise, so they show at any size on screen.
    const float lush = GrassPatchNoise(xz * 0.6 + 31.0);
    const float3 patch = lerp(float3(0.82, 0.95, 0.74) * lerp(0.82, 1.05, lush), float3(1.12, 1.05, 0.8), dry);
    float3 colour = vivid * shade * tint * lerp(1.0, patch, lerp(0.7, 1.0, contrast));
    // a weed's leaves deeper and bluer green, a stalk straw-coloured with a brown seed head (both from the ground's
    // light, so they sit in its shadow and sun); kept to the ground's colour while the tuft is a speck on screen
    if (weed) {
        colour = lerp(colour, colour * float3(0.72, 0.92, 0.78), contrast);
    } else if (stalk) {
        // at most about one and a half times the ground's brightness at the tip: brighter reads as frost
        const float3 hue = step >= 2 ? float3(0.85, 0.62, 0.4) : float3(1.25, 1.05, 0.65);
        const float3 straw = grey * lerp(0.55, 1.2, lift) * hue;
        colour = lerp(colour, straw, contrast);
    }
    // a flower's head is lit as the ground it grows from is
    if (flower && step >= 2) {
        const float light = grey * 1.7;
        colour = light * (flowerSeed < 0.15 ? float3(0.95, 0.95, 0.9) : float3(1.0, 0.85, 0.25));
    }
    result.colour = Look.x > 0.5 ? float3(1.0, 0.0, 1.0) : colour;
    return result;
}

float4 GrassPS(GrassVertex input) : SV_Target
{
    return float4(input.colour, 1.0);
}

// The meadow's tint at xz as GrassVS tints a full-size tuft, held at 1 at most (the carpet only multiplies): drier
// and yellower or lusher and darker patches a few units across.
float3 GrassCarpetPatch(float2 xz)
{
    const float dry = smoothstep(0.35, 0.8, GrassPatchNoise(xz * 0.25));
    const float lush = GrassPatchNoise(xz * 0.6 + 31.0);
    const float3 patch = lerp(float3(0.82, 0.95, 0.74) * lerp(0.82, 1.05, lush), float3(1.12, 1.05, 0.8), dry);
    return min(patch / 1.05, 1.0);
}

uint GrassPackFactor(float3 f)
{
    const uint3 q = (uint3)round(saturate(f) * 255.0);
    return q.r | (q.g << 8) | (q.b << 16) | (255u << 24);
}

// Half resolution: one factor per 2x2 block of pixels, from the block's middle (the patches and the clumps are
// broad; the grain under a few pixels fades out anyway), read back per block by GrassCarpetPS.
uint2 GrassCarpetSize()
{
    return (uint2(ViewRect.zw) + 1) / 2;
}

[numthreads(8, 8, 1)]
void GrassCarpetCS(uint3 id : SV_DispatchThreadID)
{
    const uint2 size = GrassCarpetSize();
    if (id.x >= size.x || id.y >= size.y) {
        return;
    }
    const uint index = id.y * size.x + id.x;
    CarpetOut[index] = GrassPackFactor(float3(1.0, 1.0, 1.0));
    const int2 pixel = int2(ViewRect.xy) + int2(min(id.xy * 2 + 1, uint2(ViewRect.zw) - 1));
    const float depth = SceneDepth.Load(int3(pixel, 0));
    if (depth >= 1.0) {
        return; // the sky
    }
    const float3 seen = GrassWorldAt(pixel, depth);
    const float2 xz = seen.xz;
    if (xz.x < 1.0 || xz.y < 1.0 || xz.x > (Field.x - 2.0) * Rings.w || xz.y > (Field.y - 2.0) * Rings.w) {
        return;
    }
    const float h = GrassFieldHeightAt(xz);
    const float distance = length(seen - Eye.xyz);
    // the ground itself above the water, not a unit, building or tuft standing on it (the drawn mesh is coarser than
    // the field far off)
    if (h <= Field.z + 0.02 || abs(seen.y - h) > 0.25 + distance * 0.004) {
        return;
    }
    const float2 slope = float2(GrassFieldHeightAt(xz + float2(0.5, 0.0)) - GrassFieldHeightAt(xz - float2(0.5, 0.0)),
                                GrassFieldHeightAt(xz + float2(0.0, 0.5)) - GrassFieldHeightAt(xz - float2(0.0, 0.5)));
    const float steep = smoothstep(0.75, 0.5, length(slope));
    if (steep <= 0.0) {
        return;
    }
    const float decal = Rings.z > 0.5 ? GrassDecalAt(pixel) : 0.0;
    const float3 colour = SceneColour.Load(int3(pixel, 0)).rgb;
    const float grassy = (Strata.x > 0.5 ? GrassMaterial(xz, colour) : GrassLikeness(colour)) * steep * (1.0 - decal);
    if (grassy <= 0.01) {
        return;
    }
    // where the tufts are big enough to read (GrassVS's contrast) the carpet gives way to them, down to a third
    const float pixelSize = distance / max(Eye.w, 1.0);
    const float tuftPixels = Tuft.x / max(pixelSize, 1e-5);
    const float amount = grassy * Look.y * lerp(1.0, 0.35, smoothstep(4.0, 12.0, tuftPixels));
    // clumps of the cull's meadow (2.6 and 0.9 units, turned off the map's grid): each fades out where it falls under
    // about six pixels (three samples of this half-resolution grid)
    const float2 turned = float2(dot(xz, float2(0.8, 0.6)), dot(xz, float2(-0.6, 0.8)));
    const float w0 = saturate(2.6 / pixelSize / 6.0 - 1.0);
    const float w1 = saturate(0.9 / pixelSize / 6.0 - 1.0);
    float grain = (GrassPatchNoise(turned / 2.6) - 0.5) * 0.6 * w0;
    if (w1 > 0.0) {
        grain += (GrassPatchNoise(turned / 0.9 + 13.0) - 0.5) * 0.5 * w1;
    }
    float3 tint = GrassCarpetPatch(xz) * (0.92 + 0.16 * grain);
    if (Look.x > 0.5) {
        tint = float3(1.0, 0.0, 1.0); // ren_GrassDebug: where the carpet lies
    }
    CarpetOut[index] = GrassPackFactor(lerp(float3(1.0, 1.0, 1.0), min(tint, 1.0), saturate(amount)));
}

float4 GrassCarpetVS(uint vertex : SV_VertexID) : SV_Position
{
    const float2 corner = float2((vertex << 1) & 2, vertex & 2);
    return float4(corner * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
}

float3 GrassCarpetFactor(int2 cell, uint2 size)
{
    const uint packed = Carpet[(uint)clamp(cell.y, 0, (int)size.y - 1) * size.x + (uint)clamp(cell.x, 0, (int)size.x - 1)];
    return float3(packed & 255u, (packed >> 8) & 255u, (packed >> 16) & 255u) / 255.0;
}

float4 GrassCarpetPS(float4 position : SV_Position) : SV_Target
{
    const float2 local = position.xy - ViewRect.xy;
    if (any(local < 0.0) || any(local >= ViewRect.zw)) {
        discard;
    }
    // the half-resolution factor of this pixel's block (the factors are smooth: one read, no blend between blocks)
    const uint2 size = GrassCarpetSize();
    const float3 factor = GrassCarpetFactor(int2(local * 0.5), size);
    if (all(factor >= 0.999)) {
        discard;
    }
    return float4(factor, 1.0);
}
)hlsl";
} // namespace moho
