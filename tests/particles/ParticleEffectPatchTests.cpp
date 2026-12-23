// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
// Host test of the particle.fx source patch (src/moho/particles/ParticleEffectPatch): it must refuse text it does not
// recognise and leave it untouched, patch a minimal source that has the shape the patch relies on, and, when
// SCFA_STOCK_FX_DIR names a folder with FAF's stock particle.fx (extract it from effects.nx2; the file is not part of
// this repository), patch it completely and consistently.

#include <cstdlib>
#include "platform/EnvNames.h"
#include <fstream>
#include <iterator>
#include <string>

#include <gtest/gtest.h>

#include "moho/particles/ParticleEffectPatch.h"

namespace
{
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

  // The parts of particle.fx the patch looks at, in the same order and with the same text.
  const char* kMinimal = R"FX(
float4x4 Projection;
float4x4 WorldToProjection;
struct WORLD_OUTPUT {
   float4 mPos  : POSITION;
};
WORLD_OUTPUT WorldVS(float2 Corner : POSITION0, float2 Size: TEXCOORD0, uniform bool inAnimTexture, uniform bool inFlat)
{
    WORLD_OUTPUT Out = (WORLD_OUTPUT)0;
    float t = 0;
    float3 pos = float3(0,0,0);
		// Billboard the quads.
		pos += float3(Corner, 0) * (Size.x + (Size.y * t));
    return Out;
}
WORLD_OUTPUT WorldVSAlign(float2 Corner : POSITION0, float2 Size: TEXCOORD0, uniform bool inAnimTexture, uniform bool nomovement)
{
    WORLD_OUTPUT Out = (WORLD_OUTPUT)0;
    float t = 0;
    float3 pos = float3(0,0,0);
			pos = mul( float4(pos, 1), ViewMatrix );
    return Out;
}
struct PS_OUTPUT {
   float4 color : COLOR0;
};
PS_OUTPUT WorldPS(WORLD_OUTPUT inData)
{
	PS_OUTPUT o = (PS_OUTPUT)0;
	return o;
}
technique TRamp_ADD
{
	pass P0
	{
		AlphaState( AlphaBlend_SrcAlpha_One )
		DepthState( Depth_Enable_Less_Write_None )
		RasterizerState( Rasterizer_Cull_None )

		VertexShader = compile vs_1_1 WorldVS(false,false);
		PixelShader = compile ps_2_0 WorldPS();
	}
}
technique TRamp_ALPHABLEND
{
	pass P0
	{
		AlphaState( AlphaBlend_SrcAlpha_InvSrcAlpha_Write_RGB )
		DepthState( Depth_Enable_Less_Write_None )
		RasterizerState( Rasterizer_Cull_None )

		VertexShader = compile vs_1_1 WorldVS(false,false);
		PixelShader = compile ps_2_0 WorldPS();
	}
}
technique TRampFlat_ADD
{
	pass P0
	{
		AlphaState( AlphaBlend_SrcAlpha_One )
		DepthState( Depth_Enable_Less_Write_None )
		RasterizerState( Rasterizer_Cull_None )

		VertexShader = compile vs_1_1 WorldVS(false,true);
		PixelShader = compile ps_2_0 WorldPS();
	}
}
technique TRamp_PREMODALPHA
{
	pass P0
	{
		AlphaState( AlphaBlend_One_InvSrcAlpha_Write_RGB )
		DepthState( Depth_Enable_Less_Write_None )
		RasterizerState( Rasterizer_Cull_None )

		VertexShader = compile vs_1_1 WorldVS(false,false);
		PixelShader = compile ps_2_0 WorldPS();
	}
}
technique TRamp_MODULATEINVERSE
{
	pass P0
	{
		AlphaState( AlphaBlend_Zero_InvSrcColor )
		DepthState( Depth_Enable_Less_Write_None )
		VertexShader = compile vs_1_1 WorldVS(false,false);
		PixelShader = compile ps_2_0 WorldPS();
	}
}
technique TLight_ADD
{
	pass P0
	{
		VertexShader = compile vs_1_1 WorldVS(false,true);
		PixelShader = compile ps_2_0 LightPS();
	}
}
)FX";

} // namespace

TEST(
  ParticleEffectPatch,
  RefusesUnknownText
)
{
  for (const std::string original : {std::string(), std::string("float4 main() : COLOR { return 0; }\n")}) {
    std::string text = original;
    const moho::ParticleEffectPatchResult result = moho::PatchParticleEffect(text);
    EXPECT_TRUE(!result.patched);
    EXPECT_TRUE(!result.error.empty());
    EXPECT_EQ(text, original);
  }
}

TEST(
  ParticleEffectPatch,
  MinimalSource
)
{
  std::string text = kMinimal;
  const moho::ParticleEffectPatchResult result = moho::PatchParticleEffect(text);
  EXPECT_TRUE(result.patched);
  EXPECT_TRUE(
    result.techniques == 4
  ); // the ADD, ALPHABLEND, PREMODALPHA and flat ADD ones; neither MODULATE nor the TLight technique
  EXPECT_TRUE(result.softened == 3); // the flat one stays hard-edged
  EXPECT_TRUE(Count(text, "technique TRamp_ADD_LR") == 1U);
  EXPECT_TRUE(Count(text, "technique TRamp_ALPHABLEND_LR") == 1U);
  EXPECT_TRUE(Count(text, "technique TRamp_PREMODALPHA_LR") == 1U);
  EXPECT_TRUE(Count(text, "MODULATEINVERSE_LR") == 0U);
  EXPECT_TRUE(Count(text, "TLight_ADD_LR") == 0U);
  EXPECT_TRUE(Count(text, "LRCull(") >= 2U);                      // the declaration and the aligned quads' hook
  EXPECT_TRUE(Count(text, "WorldPSSoftLRPremultiplied()") == 1U); // only the ALPHABLEND twin
  EXPECT_TRUE(Count(text, "WorldPSSoftLR()") == 1U);              // the ADD twin
  EXPECT_TRUE(Count(text, "WorldPSSoftLRPremod()") == 1U);        // the PREMODALPHA twin
  EXPECT_TRUE(Count(text, "technique LRComposite") == 1U);
  EXPECT_EQ(Count(text, "float4 LRRect"), 1U);        // the composite covers only the rectangle it is given
  EXPECT_EQ(Count(text, "tex2D(LRDepthSampler"), 0U); // after the composite's discard only explicit levels
  EXPECT_TRUE(Count(text, "LRDownsamplePS2") >= 2U && Count(text, "LRDownsamplePS4") >= 2U);
  EXPECT_TRUE(Braces(text) == Braces(std::string(kMinimal)));

  // Soft particles: the full-resolution ADD / ALPHABLEND techniques use WorldPSSoft, PREMODALPHA the premodulated one;
  // MODULATE and TLight keep their shaders; the soft shaders are defined before the first technique that uses them.
  EXPECT_TRUE(Count(text, "WorldPSSoft()") == 2U);
  EXPECT_TRUE(Count(text, "WorldPSSoftPremod()") == 1U);
  EXPECT_TRUE(Count(text, "WorldPS()") == 1U);      // MODULATEINVERSE
  EXPECT_TRUE(Count(text, "WorldPSFaint()") == 2U); // the flat ADD technique and its twin: no soft edge, the discard
  EXPECT_TRUE(Count(text, "LightPS()") == 1U);
  EXPECT_TRUE(Count(text, "float4 SoftParams") == 1U);
  EXPECT_TRUE(text.find("PS_OUTPUT WorldPSSoft(") < text.find("technique TRamp_ADD"));
  EXPECT_TRUE(text.find("PS_OUTPUT WorldPSSoftPremod(") < text.find("technique TRamp_PREMODALPHA"));
  EXPECT_TRUE(text.find("PS_OUTPUT WorldPS(") < text.find("PS_OUTPUT WorldPSSoft("));
  EXPECT_TRUE(text.find("float SoftFade(") < text.find("PS_OUTPUT WorldPSSoft("));
  EXPECT_TRUE(text.find("float4 SoftParams") < text.find("float SoftFade("));

  // Faint texels: the five softened shaders (two at full resolution, three twins), the two flat ones and the flat
  // ALPHABLEND twin discard below SoftParams.z, before the fade; the helper comes before its first use.
  EXPECT_TRUE(Count(text, "void FaintDiscard(") == 1U);
  EXPECT_TRUE(Count(text, "FaintDiscard(color.a)") + Count(text, "FaintDiscard(max(") == 8U);
  EXPECT_TRUE(text.find("strength < SoftParams.z") != std::string::npos);
  EXPECT_TRUE(text.find("void FaintDiscard(") < text.find("PS_OUTPUT WorldPSSoft("));
  EXPECT_TRUE(
    text.find("FaintDiscard(", text.find("PS_OUTPUT WorldPSSoft(")) <
    text.find("SoftFade(", text.find("PS_OUTPUT WorldPSSoft("))
  );

  // The vertex shader hooks sit where the quad is still the particle's centre.
  EXPECT_TRUE(text.find("LRCull") < text.find("WORLD_OUTPUT WorldVS("));
  EXPECT_TRUE(text.find("return Out;", text.find("WORLD_OUTPUT WorldVS(")) < text.find("pos += float3(Corner, 0)"));

  // The flash pull (muzzle flashes toward the camera) sits in the billboard hook of WorldVS, before the size test that
  // uses the pulled position.
  EXPECT_EQ(Count(text, "float4 FlashParams"), 1U);
  EXPECT_EQ(Count(text, "FlashParams.x > 0"), 1U);
  // The size test stands before the pull and takes the position the CPU's estimate has; a large quad is not pulled.
  EXPECT_LT(text.find("bool scfaLarge = LRIsLarge("), text.find("FlashParams.x > 0"));
  EXPECT_TRUE(text.contains("!inFlat && !scfaLarge && FlashParams.x > 0"));
  // Lifetimes are in game ticks, and the pull never reaches the camera or divides by its distance of 0.
  EXPECT_TRUE(text.contains("float4 FlashParams = float4(0, 2.5, 6, 0);"));
  EXPECT_TRUE(text.contains("pos += toCamera * min(flashPull / max(length(toCamera), 0.001), 0.5);"));
  // The size test takes a positive depth: the w of WorldVS's projection, and WorldVSAlign's view z with its sign turned
  // (in view space the camera looks along -z).
  EXPECT_TRUE(text.contains("LRCull(Size.x + (Size.y * t), -pos.z)"));

  // The soft edge follows the particle's size: both vertex shaders hand it on, every soft shader passes it.
  EXPECT_EQ(Count(text, "float mScfaSize : TEXCOORD7;"), 1U);
  EXPECT_EQ(Count(text, "Out.mScfaSize = Size.x + (Size.y * t);"), 2U);
  EXPECT_EQ(Count(text, "inData.mPos.z, inData.mScfaSize, "), 5U);

  // A patched source is not patched twice.
  std::string again = text;
  const moho::ParticleEffectPatchResult second = moho::PatchParticleEffect(again);
  EXPECT_TRUE(!second.patched);
  EXPECT_EQ(again, text);
}

TEST(
  ParticleEffectPatch,
  StockParticleFx
)
{
  const char* const directory = std::getenv(SCFA_ENV("STOCK_FX_DIR"));
  if (directory == nullptr) {
    std::printf("particle.fx check skipped (SCFA_STOCK_FX_DIR is not set)\n");
    return;
  }
  std::ifstream in(std::string(directory) + "/particle.fx", std::ios::binary);
  if (!in) {
    std::printf("particle.fx check skipped (no particle.fx in %s)\n", directory);
    return;
  }
  const std::string original((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  std::string text = original;
  const moho::ParticleEffectPatchResult result = moho::PatchParticleEffect(text);
  EXPECT_TRUE(result.patched);
  // 8 tags (TRamp, TRampAnimate, TRampAlign, TRampAnimateAlign, TRampAnimateAlignToBone, TRampAlignToBone, TRampFlat,
  // TRampAnimateFlat) x 3 blends.
  EXPECT_TRUE(result.techniques == 24);
  EXPECT_TRUE(result.softened == 18); // not the Flat and AnimateFlat tags
  EXPECT_TRUE(Count(text, "WorldPSSoft()") + Count(text, "WorldPSSoftPremod()") == 18U);
  // The 6 flat techniques and their ADD and PREMODALPHA twins skip faint texels (the ALPHABLEND twins do it in
  // WorldPSLRPremultiplied).
  EXPECT_TRUE(Count(text, "WorldPSFaint()") == 6U);
  EXPECT_TRUE(Count(text, "WorldPSFaintPremod()") == 4U);
  EXPECT_TRUE(Braces(text) == Braces(original));
  EXPECT_TRUE(Count(text, "_LR\n") + Count(text, "_LR\r\n") == 24U);
}
