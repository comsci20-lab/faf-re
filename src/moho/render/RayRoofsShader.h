// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation.
//
// HLSL helpers of `ren_RayRoofs` (RayRoofs.h), put in front of a tracing kernel's own source together with
// `#define SCFA_RAY_ROOFS 1`: whether a ray stays above everything the ray scene holds along its way, so that tracing
// it would find nothing. `grid` and `size` are a RayRoofGrid's `place` and `size`.

namespace moho
{
  inline constexpr char kRayRoofsShaderHelpers[] = R"hlsl(
StructuredBuffer<uint> RayRoofs : register(t3);

// The highest place over the square with its low corner at `low`, no wider than a cell.
float RayRoofOver(float2 low, float4 grid, float4 size)
{
    const int2 cell = int2(floor((low - grid.xy) * grid.z));
    float roof = -1.0e9; // outside the cells there is nothing
    if (all(cell >= 0) && all(cell < int2(size.xy))) {
        const uint index = (uint)cell.y * (uint)size.x + (uint)cell.x;
        const uint pair = RayRoofs[(uint)grid.w + (index >> 1)];
        const uint held = ((index & 1u) != 0u) ? (pair >> 16) : (pair & 0xFFFFu);
        roof = (held == 0xFFFFu) ? 1.0e9 : held * 0.0078125;
    }
    return roof;
}

// True when nothing reaches the ray between `from` and `to` along `direction`. The ray is cut into parts no wider than
// a cell, less a margin for rounding (the 0.01 here, the rest in `size.z`), and each must stay above its square's roof.
bool RayMissesRoofs(float3 origin, float3 direction, float from, float to, float4 grid, float4 size)
{
    const float3 start = origin + direction * from;
    const float3 way = direction * (to - from);
    const int parts = max((int)ceil(max(abs(way.x), abs(way.z)) * size.z), 1);
    bool misses = size.w > 0.0 && parts <= 12;
    const float3 part = way / parts;
    [loop]
    for (int i = 0; i < parts && misses; ++i) {
        const float3 a = start + part * i;
        const float3 b = a + part;
        misses = min(a.y, b.y) - 0.02 > RayRoofOver(min(a.xz, b.xz) - 0.01, grid, size);
    }
    return misses;
}
)hlsl";
} // namespace moho
