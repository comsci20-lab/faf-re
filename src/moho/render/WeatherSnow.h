// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation.
//
// Snow on the ground for `ren_Weather` (Weather.h), appended to FAF's terrain.fx on every renderer: `TWeatherSnow`
// draws on the terrain mesh after the ground and its decals, so it covers the whole map at every zoom. The snow is lit
// like the ground (the map's sun, ambience, shadow fill and shadow map, the ground's own normal map), with a cold sky
// in the shade and a soft top so sunlit snow keeps its relief. It lies where the ground faces up; as the amount falls
// it melts off slopes and sunlit ground first and stays longest in hollows and shade, along a line a slow drift moves.
#include <string_view>

#include "moho/render/WeatherSnowTone.h"

namespace moho
{
  /**
   * What `kWeatherSnowSource` takes from terrain.fx. A backend compiles the whole effect as one program, so a name the
   * file no longer has would break every ground shader, not only the snow: the pass is appended only when all are
   * there.
   */
  inline constexpr std::string_view kWeatherSnowNeeds[] = {
    "struct VS_OUTPUT",
    "mTexWT",
    "mTexSS",
    "mShadow",
    "VS_OUTPUT TerrainVS(",
    "float4 SampleScreen(",
    "float ComputeShadow(",
    "NormalSampler",
    "ShadowsEnabled",
    "WaterElevation",
    "SunDirection",
    "SunColor",
    "SunAmbience",
    "LightingMultiplier",
    "ShadowFillColor",
    "CameraPosition",
  };

  /** The effect's text has every name the snow pass uses. */
  [[nodiscard]] inline bool WeatherSnowFits(
    const std::string_view effect
  )
  {
    for (const std::string_view need : kWeatherSnowNeeds) {
      if (effect.find(need) == std::string_view::npos) {
        return false;
      }
    }
    return true;
  }

  inline constexpr char kWeatherSnowSource[] = SCFA_WEATHER_SNOW_DISPLAY_HLSL R"FX(
// Wetness, snow, lightning flash and how much the rain dims the light, 0..1 each.
float4 WeatherGround;
// The debug view (0 off, 1 the ground's normal as colour, 2 green where it is used, red where the facet is), the wind's
// direction over the ground (x, z), and when the HDR pass's curve follows its number x 1000 plus the exposure x 100 plus
// the roll-off's knee (else 0).
float4 WeatherSnowParams;
// The hour's light against the map's own, a colour: the snow is a display colour and takes the day from it.
float4 WeatherSnowTint = float4(1, 1, 1, 0);

// A hash of a lattice point, 0..1.
float WeatherHash(float2 c)
{
    float3 q = frac(c.xyx * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return frac((q.x + q.y) * q.z);
}

// Smooth lattice noise, 0..1: each corner its own hash, blended with a smooth step.
float WeatherNoise(float2 p)
{
    float2 cell = floor(p);
    float2 f = p - cell;
    float2 w = f * f * (3.0 - 2.0 * f);
    float a = WeatherHash(cell);
    float b = WeatherHash(cell + float2(1, 0));
    float c = WeatherHash(cell + float2(0, 1));
    float d = WeatherHash(cell + float2(1, 1));
    return lerp(lerp(a, b, w.x), lerp(c, d, w.x), w.y);
}

// Gradient noise, about -1..1: a random slope at each lattice point, so it has no square cells to show.
float2 WeatherGradient(float2 c)
{
    float angle = WeatherHash(c) * 6.2831853;
    return float2(cos(angle), sin(angle));
}

float WeatherGradientNoise(float2 p)
{
    float2 cell = floor(p);
    float2 f = p - cell;
    float2 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    float a = dot(WeatherGradient(cell), f);
    float b = dot(WeatherGradient(cell + float2(1, 0)), f - float2(1, 0));
    float c = dot(WeatherGradient(cell + float2(0, 1)), f - float2(0, 1));
    float d = dot(WeatherGradient(cell + float2(1, 1)), f - float2(1, 1));
    return lerp(lerp(a, b, u.x), lerp(c, d, u.x), u.y) * 1.4;
}

// WeatherGradientNoise with its slope (d/dp) worked out alongside, so the snow's normal needs one evaluation and not
// three.
float WeatherGradientNoiseD(float2 p, out float2 slope)
{
    float2 cell = floor(p);
    float2 f = p - cell;
    float2 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    float2 du = 30.0 * f * f * (f * (f - 2.0) + 1.0);
    float2 ga = WeatherGradient(cell);
    float2 gb = WeatherGradient(cell + float2(1, 0));
    float2 gc = WeatherGradient(cell + float2(0, 1));
    float2 gd = WeatherGradient(cell + float2(1, 1));
    float a = dot(ga, f);
    float b = dot(gb, f - float2(1, 0));
    float c = dot(gc, f - float2(0, 1));
    float d = dot(gd, f - float2(1, 1));
    float k = a - b - c + d;
    slope = (ga + u.x * (gb - ga) + u.y * (gc - ga) + u.x * u.y * (ga - gb - gc + gd) +
             du * float2(b - a + k * u.y, c - a + k * u.x)) * 1.4;
    return (a + (b - a) * u.x + (c - a) * u.y + k * u.x * u.y) * 1.4;
}

// How much of a pattern repeating every `period` world units shows in the slope when a pixel covers `grainScale` units:
// all of it while the pixel is under a quarter of the period, none past half, so a pattern finer than the pixels does
// not shimmer in the light.
float WeatherSlopeFade(float period, float grainScale)
{
    return saturate((period * 0.5 - grainScale) / (period * 0.25));
}

// The snow's surface over the ground at xz (world units over it): a slow swell, near the camera (`near` 0..1) ridges the
// wind drew out along its direction with finer ones turned a little against them, soft lumps of packed snow (`lumps` 1
// on a top, 0 in a hollow, 0.5 away from the camera) and a faint grain that fades before it is smaller than a pixel
// (`grainScale`: world units a pixel). `slope` is its slope along x and z, worked out with the height.
float WeatherSnowSurfaceD(float2 xz, float near, float grainScale, out float lumps, out float2 slope)
{
    float2 wind = WeatherSnowParams.yz;
    float2 across = float2(-wind.y, wind.x);
    float2 q = float2(dot(xz, wind), dot(xz, across));
    float2 dn;
    float ridgeNoise = WeatherGradientNoiseD(q * float2(0.12, 0.55), dn);
    // A rounded crest: with abs() the slope flips along a line, a hard edge between light and shade across the snow.
    float crest = sqrt(ridgeNoise * ridgeNoise + 0.04);
    float ridge = 1.2 - crest;
    // Each axis of the stretched ridge noise has its own period, so each fades on its own.
    float2 ridgeQ = -(ridgeNoise / crest) * dn * float2(0.12 * WeatherSlopeFade(1.0 / 0.12, grainScale),
                                                    0.55 * WeatherSlopeFade(1.0 / 0.55, grainScale));
    float2 r = float2(dot(q, float2(0.96, 0.28)), dot(q, float2(-0.28, 0.96)));
    float ridgeFine = WeatherGradientNoiseD(r * float2(0.35, 1.4) + 7.0, dn);
    float2 fineR = dn * float2(0.35 * WeatherSlopeFade(1.0 / 0.35, grainScale), 1.4 * WeatherSlopeFade(1.0 / 1.4, grainScale));
    float2 fineQ = fineR.x * float2(0.96, 0.28) + fineR.y * float2(-0.28, 0.96);
    float2 heightQ = (2.0 * ridge * 0.16 * ridgeQ + 0.035 * fineQ) * near;
    float2 swellSlope;
    float swell = WeatherGradientNoiseD(xz * 0.03 + 3.0, swellSlope);
    swellSlope *= 0.03;
    float swell2 = WeatherGradientNoiseD(xz * 0.071 + 11.0, dn);
    swell += 0.5 * swell2;
    swellSlope += 0.5 * 0.071 * dn;
    float height = swell * 0.7 + (ridge * ridge * 0.16 + ridgeFine * 0.035) * near;
    slope = swellSlope * 0.7 + heightQ.x * wind + heightQ.y * across;

    lumps = 0.5;
    if (near > 0.0) {
        float2 q2 = float2(dot(xz, float2(0.6, 0.8)), dot(xz, float2(-0.8, 0.6)));
        float2 d1;
        float2 d2;
        float raw = 0.5 + 0.55 * (WeatherGradientNoiseD(q2 * 1.3, d1) * 0.65 + WeatherGradientNoiseD(q2 * 3.1 + 11.0, d2) * 0.35);
        lumps = saturate(raw);
        float inside = (raw > 0.0 && raw < 1.0) ? 1.0 : 0.0;
        float2 lumpsQ = 0.55 * (d1 * 1.3 * 0.65 * WeatherSlopeFade(1.0 / 1.3, grainScale) +
                                d2 * 3.1 * 0.35 * WeatherSlopeFade(1.0 / 3.1, grainScale)) * inside;
        float k1 = saturate((0.05 - grainScale) / 0.03) * 0.004;
        float k2 = saturate((0.015 - grainScale) / 0.01) * 0.0012;
        float2 d3;
        float2 d4;
        float fine = WeatherGradientNoiseD(q2 * 7.0, d3) * k1 + WeatherGradientNoiseD(q2 * 17.0 + 5.0, d4) * k2;
        float2 surfQ = lumpsQ * 0.03 * near + d3 * 7.0 * k1 + d4 * 17.0 * k2;
        height += (lumps - 0.5) * 0.03 * near + fine;
        slope += surfQ.x * float2(0.6, 0.8) + surfQ.y * float2(-0.8, 0.6);
    }
    return height;
}

// The snow's surface height alone (the tessellated snow raises its vertices by it).
float WeatherSnowSurface(float2 xz, float near, float grainScale, out float lumps)
{
    float2 unusedSlope;
    return WeatherSnowSurfaceD(xz, near, grainScale, lumps, unusedSlope);
}

// How far above the water the bank stays bare at most, world units.
static const float WeatherSnowShoreBand = 1.2;

// How much of the ground at p (x, height, z) with normal n lies under snow, for a snow amount (0..1); `ramp` is how
// wide the edge on a slope is, `drift` the slow drift there (0..1). Slopes lose it first; on level ground it thins in
// patches from the first moment it melts (and gathers in them as it falls), sunlit ground before shade. The bank
// just above the water is wet and stays bare, breaking up in the same patches, so the snow does not end at the
// waterline as a white wall.
float WeatherSnowCover(float3 p, float3 n, float sunlit, float amount, float ramp, out float drift, out float fringe)
{
    // Gradient noise, each octave turned against the map's grid, so melting leaves round patches and not cells.
    float2 a = float2(dot(p.xz, float2(0.8, 0.6)), dot(p.xz, float2(-0.6, 0.8)));
    float2 b = float2(dot(p.xz, float2(0.28, -0.96)), dot(p.xz, float2(0.96, 0.28)));
    drift = saturate(0.5 + 0.42 * WeatherGradientNoise(a / 26.0) + 0.22 * WeatherGradientNoise(b / 7.3 + 17.0));
    float melt = 1.0 - amount;
    float edge = lerp(1.12, 0.5, amount) + (drift - 0.5) * 0.18;
    float slopeRaw = (n.y - edge) / ramp;
    float shore = saturate(1.0 - (p.y - WaterElevation - 0.05) / WeatherSnowShoreBand);
    float patchRaw = (drift * 0.85 + 0.3 - melt * 1.15 - sunlit * 0.12 * melt - shore * 1.3) / 0.2;
    float above = step(WaterElevation + 0.05, p.y);
    float cover = saturate(slopeRaw) * saturate(patchRaw) * above;
    // Bare ground just outside the edge: 1 at the edge, 0 a short way out. Any wider and it darkens spots where no snow
    // lies yet, which from far away look like smoke.
    fringe = saturate(1.0 + min(slopeRaw, patchRaw) * 4.0) * (1.0 - cover) * above * step(0.02, amount);
    return cover;
}

float4 WeatherSnowPS(VS_OUTPUT input) : COLOR
{
    float3 p = input.mTexWT.xzy;
    float3 facet = normalize(cross(ddy(p), ddx(p)));
    facet *= sign(facet.y);
    // The ground's normal map where the terrain renderer drew one this frame; otherwise (nothing there, or no normal)
    // the mesh's facet, flattened towards up and with a wider edge, so its triangles do not show. A face the map calls
    // sheer, or leaning over once the layers' own ripples are added, keeps the map's normal levelled to the horizon,
    // and one the layers' maps average short (a texture stretched down a steep face) leans to up as it shortens: the
    // facet in their place drew the mesh's triangles on steep hilltops.
    float3 mapped = SampleScreen(NormalSampler, input.mTexSS).xyz * 2 - 1;
    float mappedLength = dot(mapped, mapped);
    bool hasMap = mappedLength > 0.02 && mappedLength < 1.5;
    float3 mappedUp = normalize(float3(mapped.x, max(mapped.y, 0.02) + 2.0 * saturate(0.3 - mappedLength), mapped.z));
    // One return only: Direct3D 9's effect compiler refuses a shader that returns early from an if.
    bool debugView = WeatherSnowParams.x > 0.5;
    float distanceToEye = distance(p, CameraPosition);
    float near = saturate(1.0 - distanceToEye / 140.0);
    // Snow lies over the ground's relief and softens it near the camera; from far away the hills keep their light and
    // shade, which is what shows the land's shape under the snow.
    float soften = lerp(0.15, 0.45, near);
    float3 ground = hasMap ? normalize(lerp(mappedUp, float3(0, 1, 0), soften))
                           : normalize(lerp(facet, float3(0, 1, 0), soften + 0.1));
    float shadow = (1 == ShadowsEnabled) ? ComputeShadow(input.mShadow) : 1;
    float drift;
    float fringe;
    // What the snow lies on is the land, not a decal's relief: a crater's rim painted on level ground whitens with the
    // ground round it and does not stay bare as a ring. Only on ground whose mesh is near level, and only for more tilt
    // than the layers' own ripples have, so slopes and rock keep their snow line and no triangle shows.
    float relief = max(facet.y - ground.y, 0.0);
    float3 laid = ground;
    laid.y += relief * saturate((relief - 0.05) / 0.08) * saturate((facet.y - 0.92) / 0.06);
    float cover = WeatherSnowCover(p, laid, saturate(dot(SunDirection, ground)) * shadow, WeatherGround.y,
                                   hasMap ? 0.1 : 0.25, drift, fringe);
    clip(debugView ? 1.0 : max(cover, fringe) - 0.004);
    // The snow's surface, turned into a normal from its slope in world space, worked out with the height, so the normal
    // does not depend on the screen derivatives (they jump where a 2x2 pixel block straddles a triangle edge of the
    // ground mesh, and drew dotted lines along the edges). The slope is capped at a tilt of about 30 degrees.
    // World units a pixel, from the distance and how steeply the view meets the ground: the screen derivatives of the
    // position jump where a 2x2 pixel block straddles a triangle edge, which drew thin lines along the edges.
    float grainScale = distanceToEye * 0.0014 / max(abs(dot(normalize(CameraPosition - p), ground)), 0.25);
    float lumps;
    float2 slope;
    WeatherSnowSurfaceD(p.xz, near, grainScale, lumps, slope);
    slope *= min(1.0, 0.58 / max(length(slope), 1e-4));
    float3 n = normalize(ground - float3(slope.x, 0, slope.y));
    float3 view = normalize(CameraPosition - p);
    // Diffuse: the map's light, wrapped a little past the shadow line as light carries inside snow, with a cold sky in
    // the shade.
    // Less wrap from far away, so sunlit and shaded slopes stay apart.
    float wrap = lerp(0.1, 0.25, near);
    float lit = saturate((dot(SunDirection, n) + wrap) / (1.0 + wrap));
    float3 light = SunColor * lit * shadow + SunAmbience * float3(0.86, 0.93, 1.07);
    light = LightingMultiplier * light + ShadowFillColor * (1 - light);
    // Measured against the light level ground gets in the open sun, not taken as it is: the maps' light is well above 1,
    // which put nearly every slope at white and left the snow without relief. Level sunlit snow gives the albedo; hills
    // and drifts turned towards the sun go a little brighter, those turned away and the shade darker.
    float openLit = saturate((SunDirection.y + wrap) / (1.0 + wrap));
    // with the shadow fill as the light above gets it: maps with a strong fill put level sunlit snow at white
    float3 openSun = SunColor * openLit + SunAmbience * float3(0.86, 0.93, 1.07);
    openSun = LightingMultiplier * openSun + ShadowFillColor * (1 - openSun);
    float3 relative = min(light / max(openSun, 0.05), 1.15);
    // Bright blue-white snow; in the hollows a touch darker and bluer, as light lost inside the snow.
    float cavity = lerp(0.9, 1.0, saturate(lumps * 1.6 - 0.1));
    float3 c = float3(0.9, 0.92, 0.95) * cavity * lerp(float3(0.95, 0.98, 1.04), 1.0, cavity) * relative;
    c *= WeatherSnowTint.rgb;
    // Written as what the HDR pass's curve turns into this colour, when one follows (w).
    c = WeatherSnowDisplay(c, WeatherSnowParams.w);
#ifdef SCFA_DYN_LIGHTS_TERRAIN
    // The dynamic lights (weapons, explosions, engines) over the snow as over the bare ground under it, which the
    // snow covers: without them a shot lit the ground beside a drift and left the drift dark.
    c = DynLightsOver(c, float3(0.9, 0.92, 0.95) * cavity, DynLightTerrainFew(p, n));
#endif
    // Specular: snow measured as roughness 0.5 and an index of refraction of 1.31 (F0 0.018), the soft sheen it has
    // towards a low sun.
    float3 h = normalize(view + SunDirection);
    float nl = saturate(dot(n, SunDirection));
    float nv = max(dot(n, view), 1e-3);
    float nh = saturate(dot(n, h));
    float fresnel = 0.018 + 0.982 * pow(1.0 - saturate(dot(view, h)), 5.0);
    float a2 = 0.5 * 0.5 * 0.5 * 0.5;
    float lobe = a2 / (3.14159265 * pow(nh * nh * (a2 - 1.0) + 1.0, 2.0));
    float visibility = 0.5 / max(nl * sqrt(nv * nv * (1.0 - a2) + a2) + nv * sqrt(nl * nl * (1.0 - a2) + a2), 1e-4);
    c += SunColor * LightingMultiplier * (lobe * visibility * fresnel * nl * shadow);
    // Glitter: ice grains, each tilted its own way with a sharp lobe, flash where the sun meets the eye, brighter than
    // white so the HDR glow catches them; gone where a grain is smaller than a pixel, so far snow does not shimmer.
    float2 grainAt = p.xz * 12.0;
    float2 grainCell = floor(grainAt);
    float grain = WeatherHash(grainCell + 91.0);
    float2 tiltAngle = float2(WeatherHash(grainCell + 17.0), WeatherHash(grainCell + 53.0)) * 2.0 - 1.0;
    float3 facetNormal = normalize(n + float3(tiltAngle.x, 0, tiltAngle.y) * 0.35);
    float grainShape = saturate(1.0 - length(frac(grainAt) - 0.5) * 2.6);
    float grainPixels = grainScale * 12.0;
    float resolved = saturate((0.8 - grainPixels) / 0.4);
    float sparkle = pow(saturate(dot(facetNormal, h)), 350.0);
    c += SunColor * LightingMultiplier * (step(0.7, grain) * grainShape * sparkle * shadow * resolved * 5.0);
    // Where the drift is thin a little of the ground shows through; just outside the edge, a soft dark band where the
    // snow's depth shades the bare ground beside it.
    float coverAlpha = cover * lerp(0.85, 1.0, saturate(drift * 1.6 - 0.2));
    float alpha = coverAlpha + fringe * 0.32 * (1.0 - coverAlpha);
    float4 result = float4(c * (coverAlpha / max(alpha, 1e-4)), alpha);
    if (debugView) {
        result = float4(WeatherSnowParams.x < 1.5 ? mapped * 0.5 + 0.5 : (hasMap ? float3(0, 1, 0) : float3(1, 0, 0)), 1);
    }
    return result;
}

technique TWeatherSnow
{
    pass P0
    {
        AlphaState( AlphaBlend_SrcAlpha_InvSrcAlpha_Write_RGB )
        DepthState( Depth_Enable_LessEqual_Write_None )
        AlphaTestEnable = false;
        VertexShader = compile vs_3_0 TerrainVS(true);
        PixelShader = compile ps_3_0 WeatherSnowPS();
    }
}
)FX";

  /** What the snow's tessellated twin reads from terrain_tess.fx, which goes before it in the tessellated build. */
  inline constexpr std::string_view kWeatherSnowTessNeeds[] = {
    "struct TERRAIN_TESS_POINT",
    "TERRAIN_TESS_POINT TerrainTessVS(",
    "float4 TerrainTessFactors(",
    "float4 TerrainTessSurface(",
    "float TerrainTessFade(",
    "float3 TerrainTessWorld(",
    "TerrainTessFadeEnd",
    "nearScales",
    "farScales",
    "calculateHomogenousCoordinate",
    "ShadowMatrix",
    "VS_OUTPUT",
    "Stratum0AlbedoTile",
    "Stratum0NormalTile",
    "Stratum1AlbedoTile",
    "Stratum1NormalTile",
    "Stratum2AlbedoTile",
    "Stratum2NormalTile",
    "Stratum3AlbedoTile",
    "Stratum3NormalTile",
  };

  /** `effect` (terrain.fx with terrain_tess.fx and the snow pass on its end) has every name the twin reads. */
  [[nodiscard]] inline bool WeatherSnowTessFits(
    const std::string_view effect
  )
  {
    for (const std::string_view need : kWeatherSnowTessNeeds) {
      if (effect.find(need) == std::string_view::npos) {
        return false;
      }
    }
    return true;
  }

  // Added in our engine implementation (ren_Weather with ren_TerrainTessellation, Direct3D 12 and Vulkan): the snow
  // pass's tessellated twin, TWeatherSnowTess, drawn instead of TWeatherSnow while the terrain is tessellated. The
  // domain shader raises the snow over the original ground by its depth (deeper in the drifts, filling the cracks the
  // tessellated ground sinks into), and the pass writes depth: drawn after the units, the snow covers their feet where
  // it lies deeper, and the ambient occlusion that follows sees its rims.
  inline constexpr char kWeatherSnowTessSource[] = R"FX(
// Snow depth, world units: the least over covered ground, the most in a full drift, and the lumps' share near the camera.
static const float WeatherSnowTessThin = 0.04;
static const float WeatherSnowTessDrift = 0.1;
// How far a patch within the tessellation's reach is pulled towards the camera, in clip depth a unit of w: a few steps
// of the depth buffer. More would put far snow in front of the stones and unit feet standing on it.
static const float WeatherSnowTessHair = 0.0000005;

// How deep the snow lies at `world`, from the place alone: two triangles that share an edge must raise it alike, or a
// hairline of bare ground opens between them. Level ground stands in for the slope (the pixel shader takes the snow
// off slopes), and the sunlit share is taken as half.
float WeatherSnowDepthAt(float3 world)
{
    float drift;
    float fringe;
    float cover = WeatherSnowCover(world, float3(0, 1, 0), 0.5, WeatherGround.y, 0.1, drift, fringe);
    float distanceToEye = distance(world, CameraPosition.xyz);
    float near = saturate(1.0 - distanceToEye / 140.0);
    float lumps;
    WeatherSnowSurface(world.xz, near, 1.0, lumps);
    float depth = cover * (WeatherSnowTessThin + WeatherSnowTessDrift * drift * drift) + cover * near * (lumps - 0.5) * 0.03;
    return max(depth, 0.0) * TerrainTessFade(distanceToEye);
}

// 1 when some point of the patch a, b, c may lie within the tessellation's reach: no point of a triangle is farther
// from its nearest corner than the longest side. Such a patch's snow rises by less than the depth buffer can tell
// from the ground where the reach ends, so the whole patch gets the hair; the others equal the ground bit for bit.
float WeatherSnowTessInReach(TERRAIN_TESS_POINT a, TERRAIN_TESS_POINT b, TERRAIN_TESS_POINT c)
{
    float3 worldA = TerrainTessWorld(a.mPosition);
    float3 worldB = TerrainTessWorld(b.mPosition);
    float3 worldC = TerrainTessWorld(c.mPosition);
    float nearest = min(distance(worldA, CameraPosition.xyz),
                        min(distance(worldB, CameraPosition.xyz), distance(worldC, CameraPosition.xyz)));
    float longest = max(distance(worldA, worldB), max(distance(worldB, worldC), distance(worldC, worldA)));
    return (nearest - longest < TerrainTessFadeEnd) ? 1.0 : 0.0;
}

VS_OUTPUT WeatherSnowTessDS(float3 weights, TERRAIN_TESS_POINT a, TERRAIN_TESS_POINT b, TERRAIN_TESS_POINT c)
{
    float4 surface = TerrainTessSurface(weights, a, b, c);
    float4 position = surface;
    position.y += WeatherSnowDepthAt(surface.xyz);

    VS_OUTPUT result;
    result.nearScales = float4(Stratum0AlbedoTile.x, Stratum1AlbedoTile.x, Stratum2AlbedoTile.x, Stratum3AlbedoTile.x);
    result.farScales = float4(Stratum0NormalTile.x, Stratum1NormalTile.x, Stratum2NormalTile.x, Stratum3NormalTile.x);
    result.mPos = calculateHomogenousCoordinate(position);
    result.mTexWT = position.xzyw;
    result.mTexSS = result.mPos;
    result.mTexDecal = float4(0, 0, 0, 0);
    result.mViewDirection = normalize(position.xyz - CameraPosition.xyz);
    if (1 == ShadowsEnabled) {
        // the shadow map holds the original ground: the snow's top looks it up there, a little above
        result.mShadow = mul(surface, ShadowMatrix);
        result.mShadow.x = (+result.mShadow.x + result.mShadow.w) * 0.5;
        result.mShadow.y = (-result.mShadow.y + result.mShadow.w) * 0.5;
        result.mShadow.z -= 0.01f;
    } else {
        result.mShadow = float4(0, 0, 0, 1);
    }
    // A hair towards the camera where the reach ends: rounding alone would drop triangles of snow there.
    result.mPos.z -= WeatherSnowTessHair * WeatherSnowTessInReach(a, b, c) * result.mPos.w;
    return result;
}

technique TWeatherSnowTess
{
    pass P0
    {
        AlphaState( AlphaBlend_SrcAlpha_InvSrcAlpha_Write_RGB )
        DepthState( Depth_Enable )
        AlphaTestEnable = false;
        VertexShader = compile vs_1_1 TerrainTessVS();
        HullShader = compile hs_5_0 TerrainTessFactors();
        DomainShader = compile ds_5_0 WeatherSnowTessDS();
        PixelShader = compile ps_3_0 WeatherSnowPS();
    }
}
)FX";
} // namespace moho
