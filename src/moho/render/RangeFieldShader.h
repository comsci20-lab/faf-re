// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation.
//
// HLSL for `ren_RangeOnePass` (RangeFieldRenderer): which pixels the frame's range rings colour, found from the depth
// of the ground instead of by stencilling each ring's volume.
//  - `RangeClearCS` empties the draw's tile count.
//  - `RangeFieldCS` takes each pixel's ground point from the depth, finds the rings its grid cell lists (RangeField.h)
//    and keeps the last group with an edge band there that none of the group's fills covers. A tile of 8x8 pixels with
//    a hit writes its pixels and adds itself to the draw.
//  - `RangeTileVS`/`PS` draw those tiles, each pixel in its group's colour, opaque as frame.fx "RangeBurn".

namespace moho
{
  inline constexpr char kRangeFieldShaderSource[] = R"hlsl(
cbuffer RangeFieldConstants : register(b0)
{
    row_major float4x4 InverseViewProjection; // without the camera's position (EyeRelative.h)
    float4 ViewRect; // origin and size of the view, in target pixels
    float4 Eye;      // camera position
    float4 Heights;  // the lowest and highest ground a ring reaches
    float4 Grid;     // the grid's least x and z, then 1 / the size of a cell
    uint4 GridSize;  // cells across and down, pixels across and down
};

// RangeFieldRing: intervals of distance from the centre, low then high.
struct Ring
{
    float2 Center;
    float2 Fill;
    float4 Edges;
};

RWStructuredBuffer<uint> PixelsOut : register(u0); // a group's index + 1 per pixel, then the tiles to draw
RWByteAddressBuffer DrawArgs : register(u1);
StructuredBuffer<uint> Cells : register(t0); // cells + 1 offsets, then the entries: ring index, group << 20
StructuredBuffer<Ring> Rings : register(t1);
StructuredBuffer<float4> Colors : register(t2); // per group
StructuredBuffer<uint> Pixels : register(t3);
#ifdef __spirv__
[[vk::binding(10, 0)]]
#endif
Texture2D<float> SceneDepth : register(t6);

static const uint kTile = 8u;
static const float kSegmentAngle = 0.13962634; // 2 pi / 45: a ring is a 45-sided polygon, corners on the circle
static const float kApothem = 0.99756405;      // its sides' middles, for corners at 1

groupshared uint gHits[64];
groupshared uint gAny;

bool Within(float distance, float2 interval)
{
    return distance >= interval.x && distance < interval.y;
}

// Whether the two bounds of a distance fall on the same side of every end of the ring's intervals.
bool Settled(float low, float high, Ring ring)
{
    const float2 fill = step(ring.Fill, low.xx) - step(ring.Fill, high.xx);
    const float4 edges = step(ring.Edges, low.xxxx) - step(ring.Edges, high.xxxx);
    return !any(fill) && !any(edges);
}

// The group (+ 1) whose colour shows at a ground point, 0 for none.
uint GroupAt(float2 ground)
{
    const float2 at = (ground - Grid.xy) * Grid.z;
    if (any(at < 0.0) || any(at >= float2(GridSize.xy))) {
        return 0u;
    }
    const uint cell = (uint)at.y * GridSize.x + (uint)at.x;
    const uint base = GridSize.x * GridSize.y + 1u;
    const uint end = Cells[cell + 1u];
    uint group = 0xFFFFFFFFu;
    bool edge = false;
    bool fill = false;
    [loop]
    for (uint i = Cells[cell]; i < end; ++i) {
        const uint entry = Cells[base + i];
        if ((entry >> 20) != group) {
            if (edge && !fill) {
                break;
            }
            group = entry >> 20;
            edge = false;
            fill = false;
        }
        if (fill) {
            continue;
        }
        const Ring ring = Rings[entry & 0xFFFFFu];
        const float2 from = ground - ring.Center;
        float distance = length(from);
        // On the polygon's scale the distance is this or up to 1 / kApothem of it: the side's own angle is needed only
        // where that decides.
        [branch]
        if (!Settled(distance, distance / kApothem, ring)) {
            const float middle = (floor(atan2(from.y, from.x) / kSegmentAngle) + 0.5) * kSegmentAngle;
            float2 normal;
            sincos(middle, normal.y, normal.x);
            distance = dot(from, normal) / kApothem;
        }
        fill = Within(distance, ring.Fill);
        edge = edge || Within(distance, ring.Edges.xy) || Within(distance, ring.Edges.zw);
    }
    return edge && !fill ? group + 1u : 0u;
}

[numthreads(1, 1, 1)]
void RangeClearCS()
{
    DrawArgs.Store4(0, uint4(6u, 0u, 0u, 0u));
}

[numthreads(8, 8, 1)]
void RangeFieldCS(uint3 thread : SV_DispatchThreadID, uint3 tile : SV_GroupID, uint index : SV_GroupIndex)
{
    if (index == 0u) {
        gAny = 0u;
    }
    GroupMemoryBarrierWithGroupSync();

    uint hit = 0u;
    if (all(thread.xy < GridSize.zw)) {
        const float depth = SceneDepth.Load(int3(int2(ViewRect.xy) + int2(thread.xy), 0));
        if (depth < 1.0) {
            // The depth was drawn with Direct3D 9's pixel centres (Direct3D9PixelCentreShift): on the pixel's corner.
            const float2 local = float2(thread.xy) / ViewRect.zw;
            const float4 seen =
                mul(float4(local.x * 2.0 - 1.0, 1.0 - local.y * 2.0, depth, 1.0), InverseViewProjection);
            const float3 ground = seen.xyz / seen.w + Eye.xyz;
            if (ground.y >= Heights.x && ground.y <= Heights.y) {
                hit = GroupAt(ground.xz);
            }
        }
    }
    gHits[index] = hit;
    if (hit != 0u) {
        InterlockedOr(gAny, 1u);
    }
    GroupMemoryBarrierWithGroupSync();

    if (gAny != 0u) {
        if (all(thread.xy < GridSize.zw)) {
            PixelsOut[thread.y * GridSize.z + thread.x] = gHits[index];
        }
        if (index == 0u) {
            uint slot;
            DrawArgs.InterlockedAdd(4, 1u, slot);
            PixelsOut[GridSize.z * GridSize.w + slot] = tile.x | (tile.y << 16);
        }
    }
}

float4 RangeTileVS(uint vertexId : SV_VertexID, uint instanceId : SV_InstanceID) : SV_Position
{
    const uint packed = Pixels[GridSize.z * GridSize.w + instanceId];
    const uint2 corner = uint2(vertexId == 1u || vertexId == 2u || vertexId == 4u ? 1u : 0u,
                               vertexId == 2u || vertexId == 4u || vertexId == 5u ? 1u : 0u);
    const float2 at = float2((uint2(packed & 0xFFFFu, packed >> 16) + corner) * kTile) / ViewRect.zw;
    return float4(at.x * 2.0 - 1.0, 1.0 - at.y * 2.0, 0.0, 1.0);
}

float4 RangeTilePS(float4 position : SV_Position) : SV_Target
{
    const uint2 pixel = uint2(floor(position.xy) - ViewRect.xy);
    if (any(pixel >= GridSize.zw)) {
        discard;
    }
    const uint group = Pixels[pixel.y * GridSize.z + pixel.x];
    if (group == 0u) {
        discard;
    }
    return Colors[group - 1u];
}
)hlsl";
} // namespace moho
