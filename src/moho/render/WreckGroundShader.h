// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// HLSL for WreckGround, after GroundPatchShader.h's helpers: the scorched ground under a wreck, its glowing flecks
// while the wreck is hot, and the torn pieces of metal round it. Everything comes from the wreck's place, size and
// seed, so it never moves.

namespace moho
{
  inline constexpr char kWreckGroundShaderSource[] = R"hlsl(
cbuffer WreckGroundConstants : register(b0)
{
    row_major float4x4 ViewProjection; // world to clip
    float4 ViewRect;  // origin and size of the view, in target pixels
    float4 Eye;       // camera position, then pixels per world unit at distance 1
    float4 Field;     // the heightfield copy's samples across and down, world units between them, the first wreck drawn
    float4 Sun;       // towards the sun; 1 when SunOnGround is there
    float4 SunLight;  // the sun's light on a surface that faces it; cells along a scorch's side
    float4 SkyLight;  // the light in shadow
    float4 Ground;    // how high lying snow stands over the ground
};

struct Wreck
{
    float3 at;      // the middle of the wreck on the ground
    float radius;   // half its longer side
    float heat;     // 1 as it is made, 0 once cold
    float strength; // how much of its scorch shows
    float seed;     // 0..1
    float pieces;   // how many pieces lie round it
};

StructuredBuffer<Wreck> Wrecks : register(t0);

#define SCORCH_REACH 2.1
#define PIECE_VERTS 60

struct ScorchVertex
{
    float4 position : SV_Position;
    float2 local : TEXCOORD0;               // from the wreck's middle, in its radii
    nointerpolation float4 wreck : TEXCOORD1; // heat, strength, seed, radius
};

// A grid laid on the heightfield's own samples, so it follows the ground as the terrain does, a hair towards the eye.
ScorchVertex ScorchVS(uint vertex : SV_VertexID, uint instance : SV_InstanceID)
{
    static const uint2 kCorner[6] = {uint2(0, 0), uint2(1, 0), uint2(0, 1), uint2(0, 1), uint2(1, 0), uint2(1, 1)};
    const Wreck wreck = Wrecks[(uint)Field.w + instance];
    ScorchVertex result;
    result.position = float4(0.0, 0.0, -2.0, 1.0);
    result.local = 0.0;
    result.wreck = float4(wreck.heat, wreck.strength, wreck.seed, wreck.radius);
    const uint side = (uint)SunLight.w;
    const uint quad = vertex / 6;
    const float reach = wreck.radius * SCORCH_REACH;
    const float size = max(1.0, ceil((2.0 * reach + 1.0) / (float)side));
    const float2 origin = floor(wreck.at.xz - reach);
    const float2 cell = origin + float2(quad % side, quad / side) * size;
    if (any(cell > wreck.at.xz + reach)) {
        return result;
    }
    const float2 xz = cell + float2(kCorner[vertex % 6]) * size;
    float3 world = float3(xz.x, FieldHeightAt(xz, Field), xz.y);
    world.y += Ground.x;
    const float3 toEye = Eye.xyz - world;
    const float away = length(toEye);
    world += toEye / max(away, 0.001) * (0.03 + 0.002 * away);
    result.position = mul(float4(world, 1.0), ViewProjection);
    result.local = (xz - wreck.at.xz) / wreck.radius;
    return result;
}

// How burnt the ground is (0..1): black under and beside the wreck, ragged tongues outwards, thrown spots past them.
float ScorchAt(float2 local, float seed, float radius)
{
    const float away = length(local);
    const float2 world = local * radius;
    const float2 way = local / max(away, 0.001);
    const float tongues = Cloud(way * 2.6 + 11.0, seed * 61.0);
    const float ragged = Cloud(world * 1.3, seed * 53.0);
    const float edge = 0.75 + 1.1 * tongues;
    const float burnt = smoothstep(edge + 0.45, edge - 0.55, away + (ragged - 0.5) * 1.3);
    const float spots = smoothstep(0.62, 0.74, Cloud(world * 1.9 + 40.0, seed * 71.0)) * smoothstep(SCORCH_REACH, 1.1, away);
    return max(burnt, spots * 0.55) * smoothstep(SCORCH_REACH, SCORCH_REACH - 0.35, away);
}

// Multiplies the lit ground: soot, with the churned earth's bumps in the sun and paler ash in patches.
float4 ScorchPS(ScorchVertex input) : SV_Target
{
    const float seed = input.wreck.z;
    const float radius = input.wreck.w;
    const float burnt = ScorchAt(input.local, seed, radius) * input.wreck.y;
    clip(burnt - 0.004);
    const float2 world = input.local * radius;
    const float2 toSun = normalize(Sun.xz + 1.0e-4);
    const float relief = clamp((Cloud(world * 5.0, seed * 13.0) - Cloud((world + toSun * 0.06) * 5.0, seed * 13.0)) * 3.0, -0.5, 0.8);
    const float ash = smoothstep(0.56, 0.72, Cloud(world * 1.7 + 90.0, seed * 43.0)) * 0.2;
    // the game lays a scorch of its own under a wreck, so this one leaves some of the ground
    const float3 soot = float3(0.36, 0.33, 0.31) * (1.0 + relief) + ash;
    return float4(lerp(1.0, soot, saturate(burnt * 1.05)), 1.0);
}

// Added on top while the wreck is hot: flecks of melted metal in the soot and the glow it throws on the ground.
float4 EmberPS(ScorchVertex input) : SV_Target
{
    const float heat = input.wreck.x;
    const float seed = input.wreck.z;
    const float radius = input.wreck.w;
    const float away = length(input.local);
    const float2 world = input.local * radius;
    const float burnt = ScorchAt(input.local, seed, radius);
    // small splashes, drawn a little outwards, each cooling at its own pace from its rim in
    const float2 way = input.local / max(away, 0.001);
    const float2 drawn = world * 2.6 - way * dot(world, way) * 1.2;
    const float splash = Cloud(drawn, seed * 97.0);
    const float hold = Noise(world * 1.7 + 70.0, seed * 19.0);
    const float hot = saturate(heat * 1.5 - 0.6 * hold - 0.2 * away);
    const float level = 0.74 - 0.05 * hot;
    const float deep = saturate((splash - level) / 0.09);
    // a dark crust that cracks: bright only in the seams and where the splash is deep
    const float crust = Cloud(world * 7.0, seed * 23.0 + 3.0);
    const float seam = smoothstep(0.09, 0.0, abs(crust - 0.5));
    const float skin = saturate(0.16 + seam * 0.8 + smoothstep(0.5, 1.0, deep * hot) * 0.7);
    const float melt = smoothstep(0.0, 0.5, deep) * hot * smoothstep(1.7, 0.9, away) * skin;
    const float3 colour = lerp(float3(0.7, 0.05, 0.004), float3(1.0, 0.45, 0.09), saturate(deep * hot * skin * 1.8 - 0.2));
    const float3 thrown = float3(1.0, 0.32, 0.06) * 0.10 * heat * heat * smoothstep(1.9, 0.6, away) * (0.4 + 0.6 * burnt);
    return float4(colour * melt * 1.9 + thrown, 1.0);
}

struct PieceVertex
{
    float4 position : SV_Position;
    float3 fromEye : TEXCOORD0;
    float3 local : TEXCOORD1;               // on the piece, -1..1
    nointerpolation float2 piece : TEXCOORD2; // heat, seed
};

// A torn piece of plate: a thin bent bar whose corners are pulled about, lying on the ground.
PieceVertex PieceVS(uint vertex : SV_VertexID, uint instance : SV_InstanceID)
{
    static const uint3 kQuad[10] = { // corners: x step 0..2, y 0..1, z 0..1, packed as x + 3y + 6z; a, then a's two neighbours
        uint3(0, 1, 6), uint3(1, 2, 7), uint3(3, 9, 4), uint3(4, 10, 5), uint3(0, 3, 1), uint3(1, 4, 2),
        uint3(6, 7, 9), uint3(7, 8, 10), uint3(0, 6, 3), uint3(2, 5, 8)};
    const uint each = (uint)SkyLight.w;
    const Wreck wreck = Wrecks[(uint)Field.w + instance / each];
    const uint number = instance % each;
    PieceVertex result;
    result.position = float4(0.0, 0.0, -2.0, 1.0);
    result.fromEye = 0.0;
    result.local = 0.0;
    result.piece = 0.0;
    if ((float)number >= wreck.pieces) {
        return result;
    }
    const float own = Hash(float3(number, wreck.seed * 173.0, 3.0));
    const float4 pick = float4(Hash(float3(number, wreck.seed * 91.0, 5.0)), Hash(float3(number, wreck.seed * 57.0, 7.0)),
                               Hash(float3(number, wreck.seed * 131.0, 9.0)), Hash(float3(number, wreck.seed * 37.0, 11.0)));
    const uint3 quad = kQuad[vertex / 6];
    const uint corner = vertex % 6;
    const uint fourth = quad.y + quad.z - quad.x;
    const uint index = corner == 0 ? quad.x : (corner == 1 || corner == 4 ? quad.y : (corner == 2 || corner == 3 ? quad.z : fourth));
    const float3 step = float3(index % 3, (index / 3) % 2, index / 6);
    float3 local = step * float3(1.0, 2.0, 2.0) - 1.0;
    result.local = local;
    const float3 pull = float3(Hash(float3(index, own * 71.0, 1.0)), Hash(float3(index, own * 83.0, 2.0)), Hash(float3(index, own * 59.0, 4.0))) - 0.5;
    // few large pieces, close by; the small ones fly further; none as large as a rock a map has to reclaim
    const float large = pick.x * pick.x;
    const float size = min(lerp(0.045, 0.14, large) * sqrt(max(wreck.radius, 0.5)), 0.2);
    float3 shape = local * float3(1.0, 0.10 + 0.12 * pick.w, lerp(0.35, 0.8, pick.y)) + pull * float3(0.55, 0.12, 0.6);
    shape.y += abs(local.x) * (pick.z - 0.3) * 0.7; // the bend
    // tipped, turned
    float2 r;
    sincos((pick.w - 0.5) * 1.3, r.y, r.x);
    shape = float3(shape.x, shape.y * r.x - shape.z * r.y, shape.y * r.y + shape.z * r.x);
    sincos(own * 6.2831853, r.y, r.x);
    shape = float3(shape.x * r.x - shape.z * r.y, shape.y, shape.x * r.y + shape.z * r.x);
    float2 way;
    sincos(pick.y * 6.2831853 + (float)number * 2.399963, way.y, way.x);
    const float away = wreck.radius * lerp(1.75, 0.75, sqrt(large)) * lerp(0.65, 1.1, pick.z);
    const float2 xz = wreck.at.xz + way * away;
    const float3 world = float3(xz.x, FieldHeightAt(xz, Field) + size * 0.18, xz.y) + shape * size;
    const float distance = length(world - Eye.xyz);
    if (size * Eye.w / max(distance, 0.001) < 1.2) {
        return result;
    }
    result.position = mul(float4(world, 1.0), ViewProjection);
    result.fromEye = world - Eye.xyz;
    result.piece = float2(saturate(wreck.heat * 1.7 - 0.7 - 0.35 * (1.0 - large) * own), own);
    return result;
}

float4 PiecePS(PieceVertex input) : SV_Target
{
    float3 normal = normalize(cross(ddx(input.fromEye), ddy(input.fromEye)));
    const float3 toEye = -normalize(input.fromEye);
    normal = dot(normal, toEye) < 0.0 ? -normal : normal;
    const float seed = input.piece.y;
    const float3 p = input.local * 3.0 + seed * 50.0;
    const float worn = Noise(p.xz * 1.7 + p.y, 5.0) * 0.6 + Noise(p.xz * 5.0 + p.y, 9.0) * 0.4;
    // scorched steel, bare and bluish where the paint is gone, some of it rusty
    const float3 albedo = lerp(lerp(float3(0.07, 0.067, 0.065), float3(0.30, 0.31, 0.33), smoothstep(0.38, 0.62, worn)),
                               float3(0.24, 0.12, 0.06), 0.5 * smoothstep(0.6, 0.9, frac(seed * 13.7)));
    const float sun = SunAt(int2(input.position.xy), ViewRect, Sun.w);
    const float3 light = SkyLight.rgb * (0.7 + 0.3 * normal.y) + SunLight.rgb * (sun * saturate(dot(normal, Sun.xyz)));
    const float shine = pow(saturate(dot(normal, normalize(Sun.xyz + toEye))), 40.0) * sun * smoothstep(0.4, 0.8, worn);
    float3 colour = albedo * light + SunLight.rgb * shine * 0.6;
    // glows from one torn end inwards
    const float hot = saturate(input.piece.x * 1.6 - (1.0 - input.local.x) * 0.45 - worn * 0.4);
    colour += lerp(float3(0.7, 0.05, 0.005), float3(1.0, 0.5, 0.12), saturate(hot * 1.4 - 0.3)) * hot * 1.6;
    return float4(colour, 1.0);
}
)hlsl";
} // namespace moho
