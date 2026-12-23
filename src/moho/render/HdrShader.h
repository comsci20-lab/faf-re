// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

// Added in our engine implementation.
//
// HLSL for `ren_Hdr` (HdrRenderer): the pass that maps the first world view's floating-point frame into the head.
// The game's shaders work on display (gamma-encoded) values, so the pass decodes with a 2.2 power, applies the
// exposure and the tone curve on linear light, and encodes again. Alpha is the glow amount the bloom reads and the
// water mask; it is passed through, clamped to 0..1 as the 8-bit head would have stored it.
//
// Curves (Params.y):
// 0: clamp, the picture the 8-bit head gives (exposure still applies).
// 1: the ACES filmic fit (Krzysztof Narkowicz, "ACES Filmic Tone Mapping Curve", 2016), per channel. It changes
//    mid tones too, so the interface drawn inside the world view (selection brackets, range rings) shifts colour.
// 2 (the default): roll-off: linear light below the knee (Params.w) is kept as it is, and what lies above it is
//    compressed smoothly towards white, so the map's mid tones are unchanged and only highlights gain range.
// Params.z = 1 is a measuring view: white where any channel of the frame is above 1, black elsewhere.
//
// Automatic exposure (Mask.y = 1): `ExposureCS` meters the frame before the tone map, a log average of linear
// luminance over 4096 points weighted toward the middle of the view (the interface's pixels left out), and keeps one
// exposure in a one-element buffer across frames: the key divided by that average, within Auto.y..Auto.z, eased
// toward each frame's value (brightening at Auto.w, darkening at Mask.w per frame). `HdrPS` multiplies the light by
// it; the interface's pixels keep the exposure without it.
//
// Bloom (Auto.x > 0 in HdrPS): HdrRenderer halves the float frame five times keeping only the light above white
// (WideBloomShader.h, DownHdrPS), adds the levels back up, and HdrPS adds the result (t7, half the head's size) to the
// light before the exposure and the curve, so a bright explosion glows in light, not in the display value.
//
// The interface drawn in the world (playable boundary, selection brackets, range rings) uses colours at and near
// white, which curves 1 and 2 would change. `HdrMaskPS` runs right after that pass: it compares the frame with a copy
// taken just before it (t5, 8-bit) and writes how much the pass changed each pixel, full from 24 levels on. Where
// Mask.x is 1 the tone map blends towards the clamp curve by that amount, so the interface keeps the 8-bit picture's
// colours and faint edges of it (small changes) stay on the curve, with no bright rim on bright ground. The mask's
// other three channels hold, per colour channel, the factor that cuts a changed pixel to 1 (1 elsewhere);
// `HdrClampPS` multiplies the frame by them, so the passes after the interface (the fog of war darkens it) start from
// the values the 8-bit head would have held there.

namespace moho
{
  inline constexpr char kHdrShaderSource[] = R"hlsl(
cbuffer HdrConstants : register(b0)
{
    float4 Params; // exposure, curve, debug view, roll-off knee (linear)
    float4 Mask;   // 1 when t5 holds this frame's interface mask, automatic exposure on, restart it, darkening blend
    float4 View;   // the view's left, top, width, height in pixels
    float4 Auto;   // ExposureCS: key (linear luminance), lowest exposure, highest exposure, brightening blend;
                   // HdrPS: the bloom's strength (0: none), 1 / the head's width, 1 / its height
};

Texture2D<float4> Scene : register(t4);
Texture2D<float4> Second : register(t5); // HdrMaskPS: the frame before the interface pass; HdrPS: the mask
SamplerState Linear : register(s0);
RWStructuredBuffer<float4> ExposureState : register(u0); // ExposureCS: exposure, average, target, 1 once written
StructuredBuffer<float4> Exposure : register(t0);        // HdrPS: the same buffer
#ifdef __spirv__
[[vk::binding(11, 0)]]
#endif
Texture2D<float4> Bloom : register(t7); // HdrPS: the light above white, spread (HdrRenderer::Bloom)

groupshared float2 gMeter[256];

[numthreads(16, 16, 1)]
void ExposureCS(uint3 thread : SV_GroupThreadID, uint index : SV_GroupIndex)
{
    float2 sum = float2(0.0, 0.0);
    for (uint j = 0; j < 4; ++j) {
        for (uint i = 0; i < 4; ++i) {
            const float2 uv = (float2(thread.xy) + (float2(i, j) + 0.5) / 4.0) / 16.0;
            const int3 at = int3(int2(View.xy + uv * View.zw), 0);
            if (Mask.x > 0.5 && Second.Load(at).r > 0.0) {
                continue;
            }
            const float3 light = pow(max(Scene.Load(at).rgb, 0.0), 2.2);
            const float luminance = dot(light, float3(0.2126, 0.7152, 0.0722));
            const float2 off = (uv - 0.5) * float2(1.6, 2.0);
            const float weight = lerp(1.0, 0.35, saturate(dot(off, off)));
            sum += float2(weight * log2(luminance + 1.0e-3), weight);
        }
    }
    gMeter[index] = sum;
    GroupMemoryBarrierWithGroupSync();
    for (uint stride = 128; stride > 0; stride >>= 1) {
        if (index < stride) {
            gMeter[index] += gMeter[index + stride];
        }
        GroupMemoryBarrierWithGroupSync();
    }
    if (index == 0) {
        const float average = gMeter[0].y > 0.0 ? exp2(gMeter[0].x / gMeter[0].y) : Auto.x;
        const float target = clamp(Auto.x / max(average, 1.0e-4), Auto.y, Auto.z);
        const float4 last = ExposureState[0];
        float exposure = target;
        // a value this buffer did not get from here (a new buffer, or limits changed) restarts at the target
        if (Mask.z < 0.5 && last.w == 1.0 && last.x >= Auto.y && last.x <= Auto.z) {
            exposure = lerp(last.x, target, target > last.x ? Auto.w : Mask.w);
        }
        ExposureState[0] = float4(exposure, average, target, 1.0);
    }
}

float4 HdrVS(uint vertexId : SV_VertexID) : SV_Position
{
    const float2 corner = float2((vertexId << 1) & 2, vertexId & 2);
    return float4(corner * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
}

float3 AcesFit(float3 x)
{
    return saturate((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14));
}

float3 RollOff(float3 x, float knee)
{
    const float span = max(1.0 - knee, 1.0e-3);
    const float3 over = max(x - knee, 0.0);
    return min(x, knee) + span * (1.0 - exp(-over / span));
}

float4 HdrPS(float4 position : SV_Position) : SV_Target
{
    const float4 frame = Scene.Load(int3(int2(position.xy), 0));
    // max() also turns a NaN from any pass into 0, as the 8-bit head would have stored it.
    const float3 display = max(frame.rgb, 0.0);
    const float alpha = saturate(frame.a);

    if (Params.z > 0.5) {
        const float peak = max(display.r, max(display.g, display.b));
        return float4((peak > 1.0 ? 1.0 : 0.0).xxx, alpha);
    }

    // The interface (below) keeps the picture without bloom or metered exposure.
    const float3 plain = pow(display, 2.2) * Params.x;
    float3 light = plain;
    if (Auto.x > 0.0) {
        light += Bloom.SampleLevel(Linear, position.xy * Auto.yz, 0).rgb * (Auto.x * Params.x);
    }
    light *= Mask.y > 0.5 ? Exposure[0].x : 1.0;
    float3 mapped;
    if (Params.y < 0.5) {
        mapped = saturate(light);
    } else if (Params.y < 1.5) {
        mapped = AcesFit(light * 1.1); // 1.1: land views keep about the 8-bit picture's mean brightness
    } else {
        mapped = saturate(RollOff(light, Params.w));
    }
    if (Mask.x > 0.5) {
        mapped = lerp(mapped, saturate(plain), Second.Load(int3(int2(position.xy), 0)).r);
    }
    return float4(pow(mapped, 1.0 / 2.2), alpha);
}

float4 HdrMaskPS(float4 position : SV_Position) : SV_Target
{
    const int3 at = int3(int2(position.xy), 0);
    const float3 now = round(saturate(Scene.Load(at).rgb) * 255.0);
    const float3 before = round(saturate(Second.Load(at).rgb) * 255.0);
    const float3 change = abs(now - before);
    const float most = max(change.r, max(change.g, change.b));
    // Rounded down, so a cut value never ends above 1 (it lands at most a level under it).
    const float3 cut = (most > 0.5) ? floor(255.0 / max(Scene.Load(at).rgb, 1.0)) / 255.0 : 1.0;
    return float4(saturate(most / 24.0), cut);
}

// A later interface pass of the same frame: its strength added to the mask's red (GpuBlend::Additive, red only);
// its cut factors are written by HdrMaskPS with only green, blue and alpha written.
float4 HdrMaskAddPS(float4 position : SV_Position) : SV_Target
{
    const int3 at = int3(int2(position.xy), 0);
    const float3 change = abs(round(saturate(Scene.Load(at).rgb) * 255.0) - round(saturate(Second.Load(at).rgb) * 255.0));
    return float4(saturate(max(change.r, max(change.g, change.b)) / 24.0), 0.0, 0.0, 1.0);
}

// Multiplied into the float frame's colour (GpuBlend::Multiply, alpha kept): the mask's cut factors (t4).
float4 HdrClampPS(float4 position : SV_Position) : SV_Target
{
    return float4(Scene.Load(int3(int2(position.xy), 0)).gba, 1.0);
}

// As HdrClampPS for a later moment of the frame: the factor that cuts each pixel of the interface's mask (t5, red) to 1,
// from a copy of the frame as it is now (t4). 1 elsewhere.
float4 HdrRecutPS(float4 position : SV_Position) : SV_Target
{
    const int3 at = int3(int2(position.xy), 0);
    const float3 cut = floor(255.0 / max(Scene.Load(at).rgb, 1.0)) / 255.0;
    return float4(Second.Load(at).r > 0.0 ? cut : float3(1.0, 1.0, 1.0), 1.0);
}
)hlsl";
} // namespace moho
