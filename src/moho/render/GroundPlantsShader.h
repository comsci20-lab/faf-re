// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation (`ren_GrassPlants`): the plants that stand between the tufts of grass
// (GrassCover): leafy weeds, ferns, bright spiky clumps, dry straw and bunches of flowers.
//
// HLSL that follows GroundStonesShader.h's in one source: `GrassCullCS` puts a plant in place of a tuft here and there,
// each kind in patches of its own, in two lists behind the stones' (a draw has room for two pictures more than the
// list needs). A plant is six cards, bent along their length and set round its foot by its kind, cut out by the
// game's own pictures of leaves and flowers. The picture gives the detail and the hue, the lit ground under the plant
// the light, so it sits in the map's own light. Leaves let the sun through from behind.

namespace moho
{
  inline constexpr char kGroundPlantsShaderSource[] = R"hlsl(
Texture2D<float4> PlantTextureA : register(t4); // leafy weed, or blades
Texture2D<float4> PlantTextureB : register(t5); // fern, or flowers

struct PlantVertex
{
    float4 position : SV_Position;
    float4 ground : COLOR0;    // the lit ground's colour, then the kind (PLANT_)
    float4 leaf : TEXCOORD0;   // the picture's coordinates, how high on the plant (0 foot, 1 top), the plant's seed
    float3 normal : TEXCOORD1;
    float3 world : TEXCOORD2;  // from the camera
};

PlantVertex PlantNone()
{
    PlantVertex result = (PlantVertex)0;
    result.position = float4(0.0, 0.0, -2.0, 1.0);
    return result;
}

PlantVertex PlantCorner(uint vertex, uint index)
{
    static const float2 kQuad[6] = {float2(0, 0), float2(1, 0), float2(0, 1), float2(0, 1), float2(1, 0), float2(1, 1)};
    const GrassTuft plant = GrassTufts[(uint)Field.w + STONE_FAR_CAPACITY + STONE_NEAR_CAPACITY + index];
    const float seed = frac(plant.seed);
    const uint kind = (uint)(plant.seed / 16.0);
    const uint card = vertex / (PLANT_STEPS * 6);
    const uint step = (vertex / 6) % PLANT_STEPS;
    const float2 corner = kQuad[vertex % 6];
    const float side = corner.x - 0.5;
    const float along = ((float)step + corner.y) / (float)PLANT_STEPS;
    const float order = (float)card / PLANT_CARDS;
    const float own = frac(seed * 17.3 + (float)card * 0.618);

    // How the card stands: its rise at the foot and at the tip (it bends evenly from one to the other), its length and
    // width and where it starts, in plant heights; and the part of the picture it shows.
    float rise0;
    float rise1;
    float reach;
    float wide;
    float start = 0.05;
    float lift = 0.0;
    float2 uv;
    if (kind == PLANT_FERN) {
        // fronds arching out of one crown; the picture's frond lies along its diagonal
        rise0 = lerp(1.0, 1.3, own);
        rise1 = lerp(-0.6, -0.15, own);
        reach = lerp(1.25, 1.75, own);
        wide = reach * 0.85;
        uv = float2(along, 1.0 - along) + side * float2(0.95, 0.95);
    } else if (kind == PLANT_LEAFY) {
        // the rosette is seen from above in the picture: a dome of layers, smaller and higher toward the top
        const float layer = lerp(1.0, 0.45, order);
        rise0 = 0.55;
        rise1 = -0.55;
        reach = 2.1 * layer;
        wide = 1.9 * layer;
        start = -0.5 * reach * 0.95;
        lift = lerp(0.02, 0.62, order);
        uv = float2(corner.x * 0.88 + 0.05, along * 0.94 + 0.03);
    } else if (kind == PLANT_FLOWER) {
        rise0 = 1.45;
        rise1 = lerp(0.85, 1.25, own);
        reach = lerp(1.1, 1.6, own);
        wide = reach * 0.72;
        start = 0.3 * own;
        uv = float2(0.13 + corner.x * 0.72, 0.97 - along * 0.95);
    } else {
        // blades, a few to a card: bright ones fan out wide, dry ones thinner, straighter, only the sheet's loose tops
        const bool dry = kind == PLANT_DRY;
        rise0 = dry ? 1.4 : 1.35;
        rise1 = dry ? lerp(0.65, 1.3, own) : lerp(0.2, 0.75, own);
        reach = lerp(1.0, 1.5, own) * 1.15;
        wide = dry ? 0.42 : 0.6;
        const float third = floor(own * 2.99);
        uv = float2(0.06 + (third + corner.x) * 0.3, dry ? 0.66 - along * 0.6 : 1.0 - along * 0.93);
    }

    const float turn = (seed + order + own * 0.08) * 6.2831853;
    float2 facing;
    sincos(turn, facing.y, facing.x);
    const float bend = rise1 - rise0;
    const float rise = rise0 + bend * along;
    const float out2 = start + reach * (sin(rise) - sin(rise0)) / bend;
    const float up = lift + reach * (cos(rise0) - cos(rise)) / bend;
    const float2 across = float2(-facing.y, facing.x);
    float2 offset = (facing * out2 + across * side * wide) * plant.height;
    const float high = max(up, 0.0) * plant.height;

    // the same slow gust as the blades', less on what lies low
    const float gust = sin(Tuft.w * 0.6 + dot(plant.foot.xz, Wind.xy) * 0.35) * 0.5 + 0.5;
    const float stir = sin(Tuft.w * 1.9 + own * 6.28 + plant.foot.x * 1.3);
    offset += Wind.xy * (gust * 0.8 + stir * 0.2) * Wind.z * high * saturate(up) * 0.8;

    PlantVertex result;
    const float3 world = plant.foot + float3(offset.x, high - 0.01, offset.y);
    result.position = mul(float4(world, 1.0), ViewProjection);
    result.ground = float4(plant.colour, (float)kind);
    result.leaf = float4(uv, saturate(up), seed);
    // the card's upper side, rounded a little across so that its two halves take the light differently
    const float3 flat = float3(-facing.x * sin(rise), cos(rise), -facing.y * sin(rise));
    result.normal = flat + float3(across.x, 0.0, across.y) * side * 0.9;
    result.world = world - Eye.xyz;
    return result;
}

PlantVertex PlantLeavesVS(uint vertex : SV_VertexID, uint instance : SV_InstanceID)
{
    if (instance >= PLANT_CAPACITY) {
        return PlantNone();
    }
    return PlantCorner(vertex, instance);
}

PlantVertex PlantStalksVS(uint vertex : SV_VertexID, uint instance : SV_InstanceID)
{
    if (instance >= PLANT_CAPACITY) {
        return PlantNone();
    }
    return PlantCorner(vertex, PLANT_CAPACITY + instance);
}

float4 PlantPS(PlantVertex input) : SV_Target
{
    const float2 uv = input.leaf.xy;
    const uint kind = (uint)(input.ground.a + 0.5);
    const float2 dx = ddx(uv);
    const float2 dy = ddy(uv);
    const bool second = kind == PLANT_FERN || kind == PLANT_FLOWER;
    const float4 picture = second ? PlantTextureB.SampleGrad(StoneSampler, uv, dx, dy)
                                  : PlantTextureA.SampleGrad(StoneSampler, uv, dx, dy);
    // a smaller picture's edges are softer and cut away more: made up for, else a plant thins out with the distance
    const float level = max(log2(max(max(length(dx), length(dy)) * 256.0, 1.0e-4)), 0.0);
    clip(any(uv < 0.0) || any(uv > 1.0) ? -1.0 : picture.a * (1.0 + level * 0.3) - 0.42);
    if (Look.x > 0.5) {
        return float4(1.0, 0.8, 0.0, 1.0); // ren_GrassDebug
    }

    const float3 ground = input.ground.rgb;
    const float grey = dot(ground, float3(0.3, 0.59, 0.11));
    const float seed = input.leaf.w;
    const float own = dot(picture.rgb, float3(0.3, 0.59, 0.11));
    const float3 hue = picture.rgb / max(own, 0.02);
    const float detail = own / 0.25; // the four pictures' leaves are about this bright
    const float3 cast = ground / max(grey, 1.0e-3);

    float3 colour;
    float petal = 0.0;
    if (kind == PLANT_DRY) {
        colour = float3(1.42, 1.12, 0.62) * lerp(1.1, 1.7, frac(seed * 9.1)) * lerp(1.0, detail, 0.7);
    } else if (kind == PLANT_SPIKY) {
        colour = lerp(hue, float3(0.95, 1.18, 0.42), 0.6) * detail * lerp(1.15, 1.5, frac(seed * 9.1));
    } else {
        // greens from the picture, drawn toward the ground's: no blue weed in a yellow meadow
        colour = lerp(hue * float3(1.1, 1.0, 0.75), cast, 0.5) * detail * lerp(0.95, 1.3, frac(seed * 9.1));
    }
    if (kind == PLANT_FLOWER) {
        // the picture's heads are pink: they keep their petals and get the patch's own colour
        petal = smoothstep(-0.02, 0.08, picture.r - picture.g);
        const float pick = frac(seed * 5.77);
        const float3 head = pick < 0.45 ? float3(1.0, 0.98, 0.92) : (pick < 0.88 ? float3(1.08, 0.82, 0.16) : float3(0.72, 0.56, 1.05));
        colour = lerp(colour, head * lerp(1.4, 2.8, saturate(own * 1.5)), petal);
    }

    // Both sides of a leaf face the light: the sky, the sun on the lit side, and on the other what comes through the
    // leaf, yellower. The foot is shaded by the leaves above it.
    const float3 toSun = normalize(Sun.xyz);
    float3 n = normalize(input.normal);
    n *= clamp(dot(n, normalize(-input.world)) * 4.0, -1.0, 1.0); // a card seen on edge has no side: no jump as it sways
    // a plant takes the light as a tuft does, not as a wall: most of its leaves look up
    n = normalize(n * 0.7 + float3(0.0, 0.6, 0.0));
    const float sun = dot(n, toSun) / max(toSun.y, 0.35);
    const float3 skyPart = GrassSkyPart(int2(input.position.xy));
    const float3 light = max(skyPart, 0.25) * (0.8 + 0.2 * n.y) +
        (1.0 - skyPart) * (saturate(sun) + 0.65 * saturate(-sun) * float3(1.0, 1.05, 0.55) * (1.0 - petal));
    const float shade = lerp(0.4, 1.0, smoothstep(0.0, 0.55, input.leaf.z));
    return float4(colour * grey * min(light, 1.6) * shade, 1.0);
}

// The plant's shadow on the ground, drawn first: a dome of leaves that lets some of the sun through.
StoneShadowVertex PlantShadowCorner(uint vertex, uint index)
{
    const GrassTuft plant = GrassTufts[(uint)Field.w + STONE_FAR_CAPACITY + STONE_NEAR_CAPACITY + index];
    const uint kind = (uint)(plant.seed / 16.0);
    const float wide = kind == PLANT_DRY ? 0.45 : (kind >= PLANT_SPIKY ? 0.65 : 0.85);
    const float tall = kind == PLANT_LEAFY ? 0.45 : 0.6;
    return StoneShadowOf(vertex, plant, float3(wide, tall, wide), tall * 0.8, 0.0);
}

StoneShadowVertex PlantLeavesShadowVS(uint vertex : SV_VertexID, uint instance : SV_InstanceID)
{
    if (instance >= PLANT_CAPACITY) {
        StoneShadowVertex none = (StoneShadowVertex)0;
        none.position = float4(0.0, 0.0, -2.0, 1.0);
        return none;
    }
    return PlantShadowCorner(vertex, instance);
}

StoneShadowVertex PlantStalksShadowVS(uint vertex : SV_VertexID, uint instance : SV_InstanceID)
{
    if (instance >= PLANT_CAPACITY) {
        StoneShadowVertex none = (StoneShadowVertex)0;
        none.position = float4(0.0, 0.0, -2.0, 1.0);
        return none;
    }
    return PlantShadowCorner(vertex, PLANT_CAPACITY + instance);
}

float4 PlantShadowPS(StoneShadowVertex input) : SV_Target
{
    const float3 skyPart = GrassSkyPart(int2(input.position.xy));
    // no edge: leaves are gaps and tips, so the shadow is densest in its middle
    const float3 toSun = normalize(Sun.xyz);
    const float3 from = input.at / input.reach;
    const float3 way = toSun / input.reach;
    const float past = length(from + way * max(-dot(from, way) / dot(way, way), 0.0));
    return float4(lerp(1.0, skyPart, 0.75 * (1.0 - smoothstep(0.25, 1.1, past))), 1.0);
}
)hlsl";
} // namespace moho
