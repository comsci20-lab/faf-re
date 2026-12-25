// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation.
//
// HLSL helpers of `ren_RayPoints` (RayPoints.h), put in front of a ray-traced pass's own source together with
// `#define SCFA_RAY_POINTS 1`. Such a pass (AmbientOcclusionShader.h, BounceLightShader.h) traces one point every
// `step` pixels and keeps, for each, the surface it lies on: its facing, its plane and how rough the depth is around
// it. The composite weighs the 4x4 points around a pixel by whether the pixel lies in their plane, so what a unit or a
// cliff takes stays on it although the points are further apart than its edge is wide.
//
// `grid` is the passes' RayGrid: pixels between two points each way, a point's place in its block of pixels (x, y),
// world units between two points at camera distance 1.

namespace moho
{
  inline constexpr char kRayPointsShaderHelpers[] = R"hlsl(
// The pixel, from the view's corner, that point `cell` traces. The last blocks can be cut by the view's edge.
int2 RayPointPixel(int2 cell, float4 grid, int2 view)
{
    return min(cell * (int)grid.x + int2(grid.yz), view - 1);
}

// How far point `id`'s rays are turned, in radians: noise per point, plus a quarter turn for each place in the block a
// moving grid takes (ren_RayPoints 2).
float RayPointSpin(uint2 id, float4 grid)
{
    const float noise = frac(52.9829189 * frac(dot(float2(id), float2(0.06711056, 0.00583715))));
    return frac(noise + dot(grid.yz / grid.x, float2(0.5, 1.0))) * 6.2831853;
}

// Elements that hold the depths of one block's pixels, four in each.
uint RayDepthsEach(uint step)
{
    return (step * step + 3) / 4;
}

// The element, after `size` points, and its component that hold the depth of pixel `local`.
uint2 RayDepthSlot(uint2 local, uint step, uint2 size)
{
    const uint2 cell = min(local / step, size - 1);
    const uint2 inside = min(local - cell * step, step - 1);
    const uint at = inside.y * step + inside.x;
    return uint2(size.x * size.y + (cell.y * size.x + cell.x) * RayDepthsEach(step) + at / 4, at % 4);
}

// A point's facing on an octahedron, 12 bits an axis, then how rough the depth is around it (1: cut-out foliage).
uint RaySurface(float3 normal, float rough)
{
    const float3 n = normal / (abs(normal.x) + abs(normal.y) + abs(normal.z));
    const float2 folded = (1.0 - abs(n.yx)) * float2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    const float2 flat = (n.z >= 0.0) ? n.xy : folded;
    const uint2 bits = uint2(round(saturate(flat * 0.5 + 0.5) * 4095.0));
    return bits.x | (bits.y << 12) | ((uint)round(saturate(rough) * 255.0) << 24);
}

float3 RaySurfaceNormal(uint surface)
{
    const float2 flat = float2(surface & 4095u, (surface >> 12) & 4095u) * (2.0 / 4095.0) - 1.0;
    float3 n = float3(flat, 1.0 - abs(flat.x) - abs(flat.y));
    const float fold = saturate(-n.z);
    n.xy += float2(n.x >= 0.0 ? -fold : fold, n.y >= 0.0 ? -fold : fold);
    return normalize(n);
}

// How much a point counts for the pixel at `seen` (from the camera, `reference` away): fully in the point's plane,
// give or take part of the points' spacing there. Where no point shares the pixel's plane, and on rough depth, the
// camera distance decides, as on the finer grid.
float RayPointWeightOn(float3 normal, float rough, float plane, float pointDistance, float3 seen, float reference,
                       float spacing)
{
    const float near = saturate(1.0 - abs(pointDistance - reference) / (reference * 0.03 + 0.05));
    const float away = abs(dot(normal, seen) - plane);
    const float same = saturate(1.0 - away / (0.05 + 0.4 * spacing * reference));
    return lerp(same + 0.02 * near, near, rough) + 1.0e-4;
}

// The same for a point's stored surface (RaySurface).
float RayPointWeight(uint surface, float plane, float pointDistance, float3 seen, float reference, float spacing)
{
    return RayPointWeightOn(RaySurfaceNormal(surface), (surface >> 24) * (1.0 / 255.0), plane, pointDistance, seen,
                            reference, spacing);
}
)hlsl";
} // namespace moho
