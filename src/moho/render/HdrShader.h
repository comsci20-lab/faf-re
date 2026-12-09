// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

// Engine addition, not in the shipped binary.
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
    float4 Mask;   // 1 when t5 holds this frame's interface mask, unused, unused, unused
};

Texture2D<float4> Scene : register(t4);
Texture2D<float4> Second : register(t5); // HdrMaskPS: the frame before the interface pass; HdrPS: the mask
SamplerState Linear : register(s0);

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

    const float3 light = pow(display, 2.2) * Params.x;
    float3 mapped;
    if (Params.y < 0.5) {
        mapped = saturate(light);
    } else if (Params.y < 1.5) {
        mapped = AcesFit(light * 1.1); // 1.1: land views keep about the 8-bit picture's mean brightness
    } else {
        mapped = saturate(RollOff(light, Params.w));
    }
    if (Mask.x > 0.5) {
        mapped = lerp(mapped, saturate(light), Second.Load(int3(int2(position.xy), 0)).r);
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
