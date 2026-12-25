// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/lighting/ModernLightingPatch.h"

#include <cstddef>
#include <initializer_list>
#include <string>

namespace moho::lighting
{
  namespace
  {
    // What both effects share: the parameters, the colour conversions and the sun's response. The parameters are set
    // every frame (ModernLighting.cpp BindFrame).
    constexpr const char* kCommonCode = R"HLSL(
// ---- modern lighting (ModernLightingPatch.cpp, ren_ModernLighting) ----
float4 scfaModernLight = float4(1.4, 1.1, 0.75, 0.7);   // sun strength, sky strength, exposure, share of the reflection kept
float4 scfaModernLight2 = float4(0.5, 0.5, 1, 7);       // fill share, ambient share, 1 = the curve is applied here, sky mip
float4 scfaSkyLight = float4(0, 0, 0, 0);               // rgb: the sky's light on level ground (linear), added to the ground's fill

float3 ScfaLinear(float3 c)
{
    return pow(max(c, 0), 2.2);
}

// Linear light to what the frame stores: exposed, through the filmic curve unless the HDR pass applies one, encoded.
float3 ScfaToFrame(float3 c)
{
    c = max(c * scfaModernLight.z, 0);
    if (scfaModernLight2.z > 0.5) {
        c = saturate(c * (2.51 * c + 0.03) / (c * (2.43 * c + 0.59) + 0.14));
    }
    return pow(c, 1.0 / 2.2);
}

// The reflected share of the environment for a surface of facing reflectance f0, as a polynomial fit of the
// integrated GGX response over roughness and viewing angle.
float3 ScfaEnvironmentResponse(float3 f0, float roughness, float nDotV)
{
    float4 r = roughness * float4(-1, -0.0275, -0.572, 0.022) + float4(1, 0.0425, 1.04, -0.04);
    float bias = min(r.x * r.x, exp2(-9.28 * nDotV)) * r.x + r.y;
    float2 scaleBias = float2(-1.04, 1.04) * bias + r.zw;
    return f0 * scaleBias.x + scaleBias.y;
}

// The sun's response per unit of its irradiance: Lambert plus a GGX highlight (Smith visibility, Schlick fresnel)
// whose strength is `highlight`. Multiply by the sun's light, n.l and the shadow.
float3 ScfaSunResponse(float3 diffuseColor, float3 f0, float roughness, float highlight, float3 n, float3 v, float3 l)
{
    float3 h = normalize(v + l);
    float nDotL = saturate(dot(n, l));
    float nDotV = abs(dot(n, v)) + 0.001;
    float nDotH = saturate(dot(n, h));
    float alpha = roughness * roughness;
    float alpha2 = alpha * alpha;
    float spread = nDotH * nDotH * (alpha2 - 1) + 1;
    float distribution = alpha2 / (3.14159265 * spread * spread);
    float k = alpha * 0.5;
    float visibility = 0.25 / ((nDotL * (1 - k) + k) * (nDotV * (1 - k) + k));
    float3 fresnel = f0 + (1 - f0) * pow(1 - saturate(dot(v, h)), 5);
    return diffuseColor + distribution * visibility * fresnel * (highlight * 3.14159265);
}

// The map's own light for the shadow side: its shadow fill and its ambient colour, brighter on what faces up.
float3 ScfaMapFill(float3 fillColor, float3 ambientColor, float multiplier, float3 n)
{
    float3 fill = ScfaLinear(fillColor) * scfaModernLight2.x + ScfaLinear(ambientColor) * (multiplier * scfaModernLight2.y);
    return fill * (0.75 + 0.25 * n.y);
}
)HLSL";

    // mesh.fx: the units' PBR() with linear light, the sky from the environment cube.
    constexpr const char* kMeshCode = R"HLSL(
float4 scfaGroundLight = float4(0, 0, 0, 0);            // rgb: the light the ground throws up (linear), w: 1 when known

float3 ScfaEnvironment(float3 direction, float mip)
{
    // (no texCUBElod in this dialect: the gradient picks the mip, as PBR() does)
    float s = exp2(mip) / 256;
    return texCUBEgrad(environmentSampler, direction, float3(s, 0, 0), float3(0, s, 0)).rgb;
}

float3 ScfaModernMeshPBR(NORMALMAPPED_VERTEX vertex, float3 albedo, float metallic, float roughness, float3 n, uniform bool hiDefShadows, float facingSpecular, float ao)
{
    float3 v = normalize(vertex.viewDirection);
    if (vertex.depth.x < 0) {
        facingSpecular *= 0.05;   // the reflection of a dielectric mostly goes under water
    }
    roughness = clamp(roughness, 0.05, 1);
    float3 base = ScfaLinear(albedo);
    float3 f0 = lerp(float3(facingSpecular, facingSpecular, facingSpecular), base, metallic);
    float3 diffuseColor = base * (1 - metallic);

    float shadow = ComputeShadow(vertex.shadow, hiDefShadows);
    float3 sun = ScfaLinear(sunDiffuse) * (lightMultiplier * scfaModernLight.x);
    float3 color = ScfaSunResponse(diffuseColor, f0, roughness, scfaModernLight.w, n, v, sunDirection) * sun * (saturate(dot(n, sunDirection)) * shadow);

    float mip = scfaModernLight2.w;
    // what faces down sees the ground, not the cube's floor
    float below = saturate(0.5 - 0.5 * n.y);
    float3 env = lerp(ScfaLinear(ScfaEnvironment(n, mip)), scfaGroundLight.rgb, below * scfaGroundLight.w);
    float3 skyDiffuse = env + ScfaMapFill(shadowFill, sunAmbient, lightMultiplier, n);
    // metal sees the ground in what it mirrors below the horizon, the edge softer the rougher it is
    float3 r = reflect(-v, n);
    float mirrorBelow = saturate(0.5 - 0.5 * r.y / max(roughness, 0.2)) * scfaGroundLight.w;
    float3 skyMirror = lerp(ScfaLinear(ScfaEnvironment(r, roughness * mip)), scfaGroundLight.rgb, mirrorBelow);
    float nDotV = abs(dot(n, v)) + 0.001;
    color += (diffuseColor * skyDiffuse + skyMirror * ScfaEnvironmentResponse(f0, roughness, nDotV) * scfaModernLight.w) * (scfaModernLight.y * ao);
    return ScfaToFrame(color);
}
)HLSL";

    // terrain.fx: the ground. No environment cube here (the effect is at its sampler limit): the sky's light comes from
    // the map's fill and ambient colours plus scfaSkyLight.
    constexpr const char* kTerrainCode = R"HLSL(
float3 ScfaGroundSky(float3 n)
{
    return ScfaMapFill(ShadowFillColor, SunAmbience, LightingMultiplier, n) + scfaSkyLight.rgb * (0.6 + 0.4 * saturate(n.y));
}

// The dynamic lights go on top of the result (LightEffectPatch), as they do on the classic colour.
float3 ScfaModernGround(float3 n, float3 v, float3 albedo, float3 f0, float roughness, float shadow, float occlusion)
{
    float3 base = ScfaLinear(albedo);
    float3 sun = ScfaLinear(SunColor) * (LightingMultiplier * scfaModernLight.x);
    float3 color = ScfaSunResponse(base, f0, roughness, scfaModernLight.w, n, v, SunDirection) * sun * (saturate(dot(n, SunDirection)) * shadow);
    color += base * ScfaGroundSky(n) * (scfaModernLight.y * occlusion);
    return ScfaToFrame(color);
}
)HLSL";

    std::size_t Count(
      const std::string& text,
      const std::string& needle,
      const std::size_t from = 0,
      const std::size_t to = std::string::npos
    )
    {
      std::size_t n = 0;
      for (std::size_t p = text.find(needle, from); p != std::string::npos && p < to; p = text.find(needle, p + 1)) {
        ++n;
      }
      return n;
    }

    // The end of the function body that starts at `begin`: the first closing brace at the start of a line.
    std::size_t BodyEnd(
      const std::string& text,
      const std::size_t begin
    )
    {
      return text.find("\n}\n", begin);
    }
  } // namespace

  PatchResult PatchMeshLighting(
    std::string& source
  )
  {
    PatchResult result;
    if (source.find(kLightParameter) != std::string::npos) {
      result.error = "mesh.fx: already patched";
      return result;
    }
    const std::string head = "float3 PBR(\n    NORMALMAPPED_VERTEX vertex,";
    if (Count(source, head) != 1) {
      result.error = "mesh.fx: PBR() not found exactly once";
      return result;
    }
    for (const char* needed :
         {"float3      sunDiffuse;",
          "float3      sunAmbient;",
          "float3      shadowFill;",
          "samplerCUBE environmentSampler"}) {
      if (Count(source, needed) != 1) {
        result.error = std::string("mesh.fx: declaration not found: ") + needed;
        return result;
      }
    }
    const std::size_t begin = source.find(head);
    const std::size_t end = BodyEnd(source, begin);
    if (
      end == std::string::npos ||
      Count(source, "float shadow = ComputeShadow(vertex.shadow, hiDefShadows);", begin, end) != 1
    ) {
      result.error = "mesh.fx: the body of PBR() changed";
      return result;
    }
    std::string text = source;
    // the new PBR() after the old one, which keeps its body under another name (nothing calls it any more)
    const std::string wrapper =
      "\n\nfloat3 PBR(\n    NORMALMAPPED_VERTEX vertex,\n    float3 albedo,\n    float metallic,\n    float "
      "roughness,\n"
      "    float3 n,\n    uniform bool hiDefShadows,\n    float facingSpecular = .04,\n    float ao = 1\n) : "
      "COLOR0\n{\n"
      "    return ScfaModernMeshPBR(vertex, albedo, metallic, roughness, n, hiDefShadows, facingSpecular, ao);\n}\n";
    text.insert(end + 2, wrapper);
    text.replace(begin, head.size(), "float3 ScfaClassicPBR(\n    NORMALMAPPED_VERTEX vertex,");
    text.insert(begin, std::string(kCommonCode) + kMeshCode + "\n");
    source = std::move(text);
    result.patched = true;
    result.sites = 1;
    return result;
  }

  PatchResult PatchTerrainLighting(
    std::string& source
  )
  {
    PatchResult result;
    if (source.find(kLightParameter) != std::string::npos) {
      result.error = "terrain.fx: already patched";
      return result;
    }
    const std::string litAnchor = "// calculate the lit pixels\nfloat4 CalculateLighting(";
    const std::string pbrHead =
      "float3 PBR(VS_OUTPUT inV, float3 albedo, float3 n, float roughness, float waterDepth) {";
    if (Count(source, litAnchor) != 1 || Count(source, pbrHead) != 1) {
      result.error = "terrain.fx: CalculateLighting or PBR() not found exactly once";
      return result;
    }

    // CalculateLighting: the modern colour in place of the classic one, before the water's tint.
    const std::size_t litBegin = source.find(litAnchor);
    const std::size_t litEnd = BodyEnd(source, litBegin);
    const std::string mapping = "    light = LightingMultiplier * light + ShadowFillColor * ( 1 - light );\n";
    const std::string classicColor = "    color.rgb = light * inAlbedo;\n";
    if (
      litEnd == std::string::npos || Count(source, mapping, litBegin, litEnd) != 1 ||
      Count(source, classicColor, litBegin, litEnd) != 1 ||
      source.find(mapping, litBegin) > source.find(classicColor, litBegin)
    ) {
      result.error = "terrain.fx: the light term of CalculateLighting changed";
      return result;
    }

    // PBR(): the modern colour in place of the classic one at its end.
    const std::size_t pbrBegin = source.find(pbrHead);
    const std::size_t pbrEnd = BodyEnd(source, pbrBegin);
    const std::string pbrReturn = "\n    return color;\n}\n";
    // where the closing lines start ("\n}\n" ends them)
    const std::size_t returnAt = pbrEnd == std::string::npos ? std::string::npos : pbrEnd + 3 - pbrReturn.size();
    if (
      pbrEnd == std::string::npos || pbrEnd < pbrBegin + pbrReturn.size() ||
      source.compare(returnAt, pbrReturn.size(), pbrReturn) != 0
    ) {
      result.error = "terrain.fx: the end of PBR() changed";
      return result;
    }
    for (const char* needed :
         {"float3 v = normalize(-inV.mViewDirection);",
          "float3 F0 = float3(facingSpecular, facingSpecular, facingSpecular);"}) {
      if (Count(source, needed, pbrBegin, pbrEnd) != 1) {
        result.error = std::string("terrain.fx: PBR() changed: ") + needed;
        return result;
      }
    }

    std::string text = source;
    // from the back, so the earlier positions stay valid
    const bool pbrFirst = pbrBegin < litBegin;
    const auto patchPbr = [&]() {
      text.insert(
        returnAt + 1,
        "    color = ScfaModernGround(n, v, albedo, F0, roughness, shadow, ambientOcclusion);   // modern lighting\n"
      );
    };
    const auto patchLit = [&]() {
      const std::size_t colorAt = text.find(classicColor, litBegin);
      text.insert(
        colorAt + classicColor.size(),
        "    color.rgb = ScfaModernGround(inNormal, -viewDirection, inAlbedo, float3(0.04, 0.04, 0.04) * "
        "saturate(specAmount), 0.7, shadow, ambientOcclusion);   // modern lighting\n"
      );
      text.insert(litBegin, std::string(kCommonCode) + kTerrainCode + "\n");
    };
    if (pbrFirst) {
      patchLit();
      // (the insertions above lie after PBR())
      patchPbr();
    } else {
      patchPbr();
      patchLit();
    }
    source = std::move(text);
    result.patched = true;
    result.sites = 2;
    return result;
  }
} // namespace moho::lighting
