// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: the sun's shadow map read for a world point, as HLSL text the weather surface
// pass and the sky's cloud shadows include. The including source declares ShadowMatrix, ShadowParams (x: 1 when
// the map is bound), ShadowCascades[9] and Sun in its constants.
#define SCFA_MESH_SUN_SEEN_HLSL                                                                                        \
  R"hlsl(
// The sun's shadow texture: the depth from the sun of the nearest thing in red, and 0 in green where that is a mesh.
Texture2D<float4> ShadowMap : register(t4);
// How much sun reaches a unit's surface at `world` (normal `n`): only meshes nearer the sun cast (the ground's depth in
// the map is scaled), four texels weighted as a bilinear lookup; 1 without a shadow map or outside it.
float MeshSunSeen(float3 world, float3 n)
{
    float seen = 1.0;
    const float4 coord = mul(float4(world, 1.0), ShadowMatrix);
    float2 uv = float2(coord.x + coord.w, coord.w - coord.y) * 0.5 / coord.w;
    bool use = ShadowParams.x > 0.0 && all(uv >= 0.0) && all(uv <= 1.0);
    float4 tile = float4(0.0, 0.0, 1.0, 1.0);
    const int count = (int)ShadowCascades[0].x;
    if (use && count > 0) {
        bool found = false;
        [unroll] for (int k = 0; k < 4; ++k) {
            if (!found && k < count) {
                const float4 box = ShadowCascades[1 + 2 * k];
                if (all(uv >= box.xy) && all(uv <= box.zw)) {
                    const float4 map = ShadowCascades[2 + 2 * k];
                    uv = uv * map.xy + map.zw;
                    tile = float4(box.xy * map.xy + map.zw, box.zw * map.xy + map.zw);
                    found = true;
                }
            }
        }
        use = found;
    }
    if (use) {
        uint width;
        uint height;
        ShadowMap.GetDimensions(width, height);
        const float2 size = float2(width, height);
        const float z = coord.z / coord.w;
        // Held off its own surface more the more it turns from the sun.
        const float bias = 0.0015 + 0.004 * (1.0 - saturate(dot(n, Sun.xyz)));
        const float2 at = uv * size - 0.5;
        const float2 f = frac(at);
        const int2 lo = int2(ceil(tile.xy * size));
        const int2 hi = max(int2(floor(tile.zw * size)) - 1, lo);
        seen = 0.0;
        [unroll] for (int t = 0; t < 4; ++t) {
            const int2 o = int2(t & 1, t >> 1);
            const int2 texel = clamp(int2(floor(at)) + o, lo, hi);
            const float4 caster = ShadowMap.Load(int3(texel, 0));
            const float lit = (caster.g > 0.5 || caster.r + bias >= z) ? 1.0 : 0.0;
            seen += lit * (o.x == 1 ? f.x : 1.0 - f.x) * (o.y == 1 ? f.y : 1.0 - f.y);
        }
    }
    return seen;
}
)hlsl"
