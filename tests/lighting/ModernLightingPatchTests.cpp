// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
// Host test of the modern lighting patch (src/moho/render/lighting/ModernLightingPatch): it refuses text it does not
// recognise and leaves it untouched, and with SCFA_STOCK_FX_DIR (a folder with FAF's stock mesh.fx and terrain.fx,
// extracted from effects.nx2) it patches both, and the patches that run after it in the effect chain (shadow filter,
// dynamic lights) still find their anchors in its text.

#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>

#include <gtest/gtest.h>

#include "platform/EnvNames.h"
#include "moho/render/WeatherSnow.h"
#include "moho/render/lighting/ModernLightingPatch.h"
#include "moho/render/lights/LightEffectPatch.h"
#include "moho/render/shadow/ShadowEffectPatch.h"
#include "moho/terrain/water/TerrainWaterLevelPatch.h"

namespace
{
  using namespace moho::lighting;

  bool ReadStock(
    const char* name,
    std::string& out
  )
  {
    const char* const dir = std::getenv(SCFA_ENV("STOCK_FX_DIR"));
    if (dir == nullptr || *dir == '\0') {
      return false;
    }
    std::ifstream in(std::string(dir) + "/" + name, std::ios::binary);
    if (!in) {
      return false;
    }
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
  }

  std::size_t Count(
    const std::string& s,
    const std::string& needle
  )
  {
    std::size_t n = 0;
    for (std::size_t p = s.find(needle); p != std::string::npos; p = s.find(needle, p + needle.size())) {
      ++n;
    }
    return n;
  }

  long Braces(
    const std::string& s
  )
  {
    long depth = 0;
    for (const char c : s) {
      depth += c == '{' ? 1 : (c == '}' ? -1 : 0);
    }
    return depth;
  }
} // namespace

TEST(
  ModernLightingPatch,
  RefusesUnknownTextAndLeavesItAlone
)
{
  for (const std::string original : {std::string(), std::string("float4 main() : COLOR0 { return 0; }")}) {
    std::string mesh = original;
    const PatchResult m = PatchMeshLighting(mesh);
    EXPECT_FALSE(m.patched);
    EXPECT_FALSE(m.error.empty());
    EXPECT_EQ(mesh, original);
    std::string terrain = original;
    const PatchResult t = PatchTerrainLighting(terrain);
    EXPECT_FALSE(t.patched);
    EXPECT_FALSE(t.error.empty());
    EXPECT_EQ(terrain, original);
  }
}

TEST(
  ModernLightingPatch,
  StockMeshKeepsTheOtherPatchesAnchors
)
{
  std::string text;
  if (!ReadStock("mesh.fx", text)) {
    GTEST_SKIP() << "no mesh.fx in SCFA_STOCK_FX_DIR";
  }
  const std::string original = text;
  const PatchResult r = PatchMeshLighting(text);
  ASSERT_TRUE(r.patched) << r.error;
  EXPECT_EQ(Count(text, "float3 PBR(\n    NORMALMAPPED_VERTEX vertex,"), 1u);
  EXPECT_EQ(Count(text, "float3 ScfaClassicPBR(\n    NORMALMAPPED_VERTEX vertex,"), 1u);
  EXPECT_EQ(Count(text, "return ScfaModernMeshPBR("), 1u);
  EXPECT_EQ(Braces(text), Braces(original));
  // the new PBR() comes after the old one and before its first caller (PBR_UEF)
  EXPECT_LT(text.find("float3 ScfaClassicPBR("), text.find("float3 PBR("));
  EXPECT_LT(text.find("float3 PBR("), text.find("float4 PBR_UEF("));

  // twice: refused, unchanged
  std::string again = text;
  EXPECT_FALSE(PatchMeshLighting(again).patched);
  EXPECT_EQ(again, text);

  // the shadow filter and the dynamic lights continue from this text
  std::string shadowed = text;
  const moho::shadowfilter::PatchResult shadow = moho::shadowfilter::PatchMeshEffect(shadowed, true);
  EXPECT_TRUE(shadow.patched) << shadow.error;
  const moho::lights::EffectPatchResult lit = moho::lights::PatchMeshEffect(shadowed);
  EXPECT_TRUE(lit.patched) << lit.error;
  std::string litOnly = text;
  EXPECT_TRUE(moho::lights::PatchMeshEffect(litOnly).patched);
}

TEST(
  ModernLightingPatch,
  StockTerrainKeepsTheOtherPatchesAnchors
)
{
  std::string text;
  if (!ReadStock("terrain.fx", text)) {
    GTEST_SKIP() << "no terrain.fx in SCFA_STOCK_FX_DIR";
  }
  const std::string original = text;
  // the water levels run first in the chain
  std::string leveled = original;
  const moho::water::TerrainWaterLevelPatchResult levels = moho::water::PatchTerrainWaterLevels(leveled);
  for (std::string* source : {&text, &leveled}) {
    if (source == &leveled && !levels.patched) {
      continue;
    }
    const std::string before = *source;
    const PatchResult r = PatchTerrainLighting(*source);
    ASSERT_TRUE(r.patched) << r.error;
    EXPECT_EQ(r.sites, 2);
    EXPECT_EQ(Count(*source, "ScfaModernGround(inNormal, -viewDirection"), 1u);
    EXPECT_EQ(Count(*source, "color = ScfaModernGround(n, v, albedo, F0"), 1u);
    EXPECT_EQ(Braces(*source), Braces(before));
    // the modern colour comes after the classic one and before the water's tint, in both functions
    const std::size_t lit = source->find("// calculate the lit pixels\nfloat4 CalculateLighting(");
    ASSERT_NE(lit, std::string::npos);
    const std::size_t modernLit = source->find("ScfaModernGround(inNormal", lit);
    EXPECT_LT(source->find("    color.rgb = light * inAlbedo;\n", lit), modernLit);
    EXPECT_LT(modernLit, source->find("ApplyWaterColor(", lit));

    std::string shadowed = *source;
    const moho::shadowfilter::PatchResult shadow = moho::shadowfilter::PatchTerrainEffect(shadowed, true);
    EXPECT_TRUE(shadow.patched) << shadow.error;
    const moho::lights::EffectPatchResult dyn = moho::lights::PatchTerrainEffect(shadowed);
    EXPECT_TRUE(dyn.patched) << dyn.error;
    // the dynamic lights go over the modern colour, before the water's tint
    const std::size_t litAt = shadowed.find("// calculate the lit pixels\nfloat4 CalculateLighting(");
    const std::size_t dynLine = shadowed.find("color.rgb = DynLightsOver(color.rgb, inAlbedo, DynLightTerrainFew(");
    ASSERT_NE(dynLine, std::string::npos);
    EXPECT_LT(shadowed.find("ScfaModernGround(inNormal", litAt), dynLine);
    EXPECT_LT(dynLine, shadowed.find("ApplyWaterColor(", litAt));
  }
}

// The snow pass is appended to terrain.fx only when the file has every name it reads (WeatherSnow.h): a missing one
// would break every ground shader of an effect compiled as one program.
TEST(
  WeatherSnowFits,
  NeedsEveryNameThePassReads
)
{
  std::string text;
  for (const std::string_view need : moho::kWeatherSnowNeeds) {
    text.append(need).append(" ...\n");
  }
  EXPECT_TRUE(moho::WeatherSnowFits(text));
  for (const std::string_view need : moho::kWeatherSnowNeeds) {
    std::string without = text;
    without.erase(without.find(need), need.size());
    EXPECT_FALSE(moho::WeatherSnowFits(without)) << need;
  }
  EXPECT_FALSE(moho::WeatherSnowFits(""));
}

// Each name the pass reads appears in it, so the list cannot fall behind the shader.
TEST(
  WeatherSnowFits,
  ListsNamesThePassUses
)
{
  const std::string_view source(moho::kWeatherSnowSource);
  for (const std::string_view need :
       {"ComputeShadow(",
        "SampleScreen(",
        "NormalSampler",
        "ShadowsEnabled",
        "WaterElevation",
        "LightingMultiplier",
        "ShadowFillColor",
        "CameraPosition",
        "TerrainVS(",
        "mTexWT",
        "mTexSS",
        "mShadow"}) {
    EXPECT_NE(source.find(need), std::string_view::npos) << need;
  }
}
