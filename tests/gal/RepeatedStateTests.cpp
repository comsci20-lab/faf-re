// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// scfa/gal/backends/common/RepeatedState.h (d3d_StateFilter): a state call is left out only when the same recording
// already made it with the same value, and everything that makes the list's state uncertain is forgotten: a new
// recording, another root signature, new descriptor heaps, and the forms of a call the filter doesn't follow.

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>

#include "scfa/gal/backends/common/RepeatedState.h"

namespace
{
  using scfa::gal::RepeatedState;
  using RootKind = RepeatedState::RootKind;

  constexpr bool kGraphics = false;
  constexpr bool kCompute = true;

  int gSignatureA = 0;
  int gSignatureB = 0;
  int gPipelineA = 0;
  int gPipelineB = 0;
} // namespace

TEST(
  GalRepeatedState,
  NothingRepeatsBeforeItWasSet
)
{
  RepeatedState state;
  // Zero and null are what an untouched record holds: the first call with them still has to go to the list.
  EXPECT_FALSE(state.Pipeline(nullptr));
  EXPECT_FALSE(state.Topology(0U));
  EXPECT_FALSE(state.StencilReference(0U));
  EXPECT_FALSE(state.RootSignature(kGraphics, nullptr));
  EXPECT_FALSE(state.SetRootArgument(kGraphics, 0U, RootKind::ConstantBuffer, 0U));
  const float factor[4]{};
  EXPECT_FALSE(state.BlendFactor(factor));
  const RepeatedState::IndexBinding index{};
  EXPECT_FALSE(state.IndexBuffer(&index));
  const RepeatedState::VertexBinding vertex{};
  EXPECT_FALSE(state.VertexBuffers(0U, 1U, &vertex));
  const RepeatedState::Viewport viewport{};
  EXPECT_FALSE(state.Viewports(1U, &viewport));
  const RepeatedState::Scissor scissor{};
  EXPECT_FALSE(state.Scissors(1U, &scissor));

  // The second time each of them repeats.
  EXPECT_TRUE(state.Pipeline(nullptr));
  EXPECT_TRUE(state.Topology(0U));
  EXPECT_TRUE(state.StencilReference(0U));
  EXPECT_TRUE(state.RootSignature(kGraphics, nullptr));
  EXPECT_TRUE(state.SetRootArgument(kGraphics, 0U, RootKind::ConstantBuffer, 0U));
  EXPECT_TRUE(state.BlendFactor(factor));
  EXPECT_TRUE(state.IndexBuffer(&index));
  EXPECT_TRUE(state.VertexBuffers(0U, 1U, &vertex));
  EXPECT_TRUE(state.Viewports(1U, &viewport));
  EXPECT_TRUE(state.Scissors(1U, &scissor));
}

TEST(
  GalRepeatedState,
  ForgetMakesEveryCallGoThroughAgain
)
{
  RepeatedState state;
  const float factor[4]{1.0f, 0.5f, 0.25f, 0.0f};
  const RepeatedState::IndexBinding index{0x1000U, 600U, 57U};
  const RepeatedState::VertexBinding vertex{0x2000U, 4096U, 32U};
  const RepeatedState::Viewport viewport{0.0f, 0.0f, 1920.0f, 1080.0f, 0.0f, 1.0f};
  const RepeatedState::Scissor scissor{0, 0, 1920, 1080};
  const auto setAll = [&] {
    int repeats = 0;
    repeats += state.Pipeline(&gPipelineA) ? 1 : 0;
    repeats += state.Topology(4U) ? 1 : 0;
    repeats += state.StencilReference(7U) ? 1 : 0;
    repeats += state.RootSignature(kGraphics, &gSignatureA) ? 1 : 0;
    repeats += state.RootSignature(kCompute, &gSignatureB) ? 1 : 0;
    repeats += state.SetRootArgument(kGraphics, 1U, RootKind::Table, 0x30U) ? 1 : 0;
    repeats += state.SetRootArgument(kCompute, 2U, RootKind::ShaderResource, 0x40U) ? 1 : 0;
    repeats += state.BlendFactor(factor) ? 1 : 0;
    repeats += state.IndexBuffer(&index) ? 1 : 0;
    repeats += state.VertexBuffers(0U, 1U, &vertex) ? 1 : 0;
    repeats += state.Viewports(1U, &viewport) ? 1 : 0;
    repeats += state.Scissors(1U, &scissor) ? 1 : 0;
    return repeats;
  };
  EXPECT_EQ(setAll(), 0);
  EXPECT_EQ(setAll(), 12);
  state.Forget(); // the list was reset, or a call changed its state behind the filter
  EXPECT_EQ(setAll(), 0);
  EXPECT_EQ(setAll(), 12);
}

TEST(
  GalRepeatedState,
  AnotherValueGoesThroughAndBecomesTheHeldOne
)
{
  RepeatedState state;
  EXPECT_FALSE(state.Pipeline(&gPipelineA));
  EXPECT_FALSE(state.Pipeline(&gPipelineB));
  EXPECT_TRUE(state.Pipeline(&gPipelineB));
  EXPECT_FALSE(state.Pipeline(&gPipelineA)); // back to the first: not a repeat of what the list holds now

  EXPECT_FALSE(state.Topology(4U));
  EXPECT_FALSE(state.Topology(5U));
  EXPECT_FALSE(state.Topology(4U));

  EXPECT_FALSE(state.StencilReference(1U));
  EXPECT_FALSE(state.StencilReference(0U));
  EXPECT_TRUE(state.StencilReference(0U));
}

TEST(
  GalRepeatedState,
  AnotherRootSignatureDropsItsArguments
)
{
  RepeatedState state;
  EXPECT_FALSE(state.RootSignature(kGraphics, &gSignatureA));
  EXPECT_FALSE(state.SetRootArgument(kGraphics, 0U, RootKind::ConstantBuffer, 0x100U));
  EXPECT_FALSE(state.SetRootArgument(kGraphics, 3U, RootKind::Table, 0x200U));
  EXPECT_TRUE(state.SetRootArgument(kGraphics, 0U, RootKind::ConstantBuffer, 0x100U));

  // The same signature again keeps them.
  EXPECT_TRUE(state.RootSignature(kGraphics, &gSignatureA));
  EXPECT_TRUE(state.SetRootArgument(kGraphics, 3U, RootKind::Table, 0x200U));

  // Another signature: the list drops every argument, so the same values have to be set again.
  EXPECT_FALSE(state.RootSignature(kGraphics, &gSignatureB));
  EXPECT_FALSE(state.SetRootArgument(kGraphics, 0U, RootKind::ConstantBuffer, 0x100U));
  EXPECT_FALSE(state.SetRootArgument(kGraphics, 3U, RootKind::Table, 0x200U));

  // And back: what was set under the first signature long ago doesn't count either.
  EXPECT_FALSE(state.RootSignature(kGraphics, &gSignatureA));
  EXPECT_FALSE(state.SetRootArgument(kGraphics, 0U, RootKind::ConstantBuffer, 0x100U));
}

TEST(
  GalRepeatedState,
  GraphicsAndComputeRootsAreApart
)
{
  RepeatedState state;
  EXPECT_FALSE(state.RootSignature(kGraphics, &gSignatureA));
  EXPECT_FALSE(state.RootSignature(kCompute, &gSignatureA)); // the same object on the other side is its own call
  EXPECT_FALSE(state.SetRootArgument(kGraphics, 0U, RootKind::ConstantBuffer, 0x100U));
  EXPECT_FALSE(state.SetRootArgument(kCompute, 0U, RootKind::ConstantBuffer, 0x100U));
  EXPECT_TRUE(state.SetRootArgument(kGraphics, 0U, RootKind::ConstantBuffer, 0x100U));

  // Another compute signature leaves the graphics arguments standing.
  EXPECT_FALSE(state.RootSignature(kCompute, &gSignatureB));
  EXPECT_TRUE(state.SetRootArgument(kGraphics, 0U, RootKind::ConstantBuffer, 0x100U));
  EXPECT_FALSE(state.SetRootArgument(kCompute, 0U, RootKind::ConstantBuffer, 0x100U));
}

TEST(
  GalRepeatedState,
  RootArgumentKindAndSlotBelongToTheValue
)
{
  RepeatedState state;
  EXPECT_FALSE(state.SetRootArgument(kGraphics, 2U, RootKind::ConstantBuffer, 0x500U));
  // The same number as another kind of argument, or in another slot, is another call.
  EXPECT_FALSE(state.SetRootArgument(kGraphics, 2U, RootKind::ShaderResource, 0x500U));
  EXPECT_FALSE(state.SetRootArgument(kGraphics, 2U, RootKind::Table, 0x500U));
  EXPECT_FALSE(state.SetRootArgument(kGraphics, 4U, RootKind::Table, 0x500U));
  EXPECT_TRUE(state.SetRootArgument(kGraphics, 2U, RootKind::Table, 0x500U));

  // A slot past the table is never followed, so it never repeats.
  EXPECT_FALSE(state.SetRootArgument(kGraphics, RepeatedState::kRootSlots, RootKind::Table, 0x600U));
  EXPECT_FALSE(state.SetRootArgument(kGraphics, RepeatedState::kRootSlots, RootKind::Table, 0x600U));
  EXPECT_FALSE(state.SetRootArgument(kGraphics, std::numeric_limits<unsigned>::max(), RootKind::Table, 0x600U));
  // The last slot inside it is.
  EXPECT_FALSE(state.SetRootArgument(kGraphics, RepeatedState::kRootSlots - 1U, RootKind::Table, 0x600U));
  EXPECT_TRUE(state.SetRootArgument(kGraphics, RepeatedState::kRootSlots - 1U, RootKind::Table, 0x600U));
}

TEST(
  GalRepeatedState,
  NewDescriptorHeapsDropArgumentsButKeepSignatures
)
{
  RepeatedState state;
  EXPECT_FALSE(state.RootSignature(kGraphics, &gSignatureA));
  EXPECT_FALSE(state.RootSignature(kCompute, &gSignatureB));
  EXPECT_FALSE(state.SetRootArgument(kGraphics, 1U, RootKind::Table, 0x700U));
  EXPECT_FALSE(state.SetRootArgument(kCompute, 1U, RootKind::Table, 0x700U));
  EXPECT_FALSE(state.Pipeline(&gPipelineA));

  state.ForgetRootArguments();
  EXPECT_FALSE(state.SetRootArgument(kGraphics, 1U, RootKind::Table, 0x700U));
  EXPECT_FALSE(state.SetRootArgument(kCompute, 1U, RootKind::Table, 0x700U));
  EXPECT_TRUE(state.RootSignature(kGraphics, &gSignatureA));
  EXPECT_TRUE(state.RootSignature(kCompute, &gSignatureB));
  EXPECT_TRUE(state.Pipeline(&gPipelineA));
}

TEST(
  GalRepeatedState,
  VertexBuffersRepeatOnlyWhenEverySlotDoes
)
{
  RepeatedState state;
  const RepeatedState::VertexBinding two[2]{{0x1000U, 4096U, 32U}, {0x9000U, 640U, 64U}};
  EXPECT_FALSE(state.VertexBuffers(0U, 2U, two));
  EXPECT_TRUE(state.VertexBuffers(0U, 2U, two));
  // Each slot alone repeats too, at its own slot.
  EXPECT_TRUE(state.VertexBuffers(0U, 1U, &two[0]));
  EXPECT_TRUE(state.VertexBuffers(1U, 1U, &two[1]));
  // The same buffer in the other slot is another call.
  EXPECT_FALSE(state.VertexBuffers(1U, 1U, &two[0]));
  // Now slot 1 differs from the pair, so the pair goes through, and then holds again.
  EXPECT_FALSE(state.VertexBuffers(0U, 2U, two));
  EXPECT_TRUE(state.VertexBuffers(0U, 2U, two));

  // Each field of the binding counts.
  RepeatedState::VertexBinding changed = two[0];
  changed.bytes = 8192U;
  EXPECT_FALSE(state.VertexBuffers(0U, 1U, &changed));
  changed.stride = 16U;
  EXPECT_FALSE(state.VertexBuffers(0U, 1U, &changed));
  changed.location = 0x1010U;
  EXPECT_FALSE(state.VertexBuffers(0U, 1U, &changed));
  EXPECT_TRUE(state.VertexBuffers(0U, 1U, &changed));
}

TEST(
  GalRepeatedState,
  VertexBufferCallsItCannotFollowForgetTheSlots
)
{
  RepeatedState state;
  const RepeatedState::VertexBinding one{0x1000U, 4096U, 32U};
  EXPECT_FALSE(state.VertexBuffers(0U, 1U, &one));
  EXPECT_TRUE(state.VertexBuffers(0U, 1U, &one));
  // Null buffers unbind the slots in the list: nothing is held any more.
  EXPECT_FALSE(state.VertexBuffers(0U, 1U, nullptr));
  EXPECT_FALSE(state.VertexBuffers(0U, 1U, &one));

  // A range that leaves the table, by its start, its end, or a sum that wraps.
  EXPECT_FALSE(state.VertexBuffers(RepeatedState::kVertexSlots, 1U, &one));
  EXPECT_FALSE(state.VertexBuffers(0U, 1U, &one));
  EXPECT_FALSE(state.VertexBuffers(RepeatedState::kVertexSlots - 1U, 2U, &one));
  EXPECT_FALSE(state.VertexBuffers(0U, 1U, &one));
  EXPECT_FALSE(state.VertexBuffers(std::numeric_limits<unsigned>::max(), 2U, &one));
  EXPECT_FALSE(state.VertexBuffers(0U, 1U, &one));
  EXPECT_FALSE(state.VertexBuffers(0U, 0U, &one));
  EXPECT_FALSE(state.VertexBuffers(0U, 1U, &one));

  // The last slot of the table is followed.
  EXPECT_FALSE(state.VertexBuffers(RepeatedState::kVertexSlots - 1U, 1U, &one));
  EXPECT_TRUE(state.VertexBuffers(RepeatedState::kVertexSlots - 1U, 1U, &one));
  EXPECT_TRUE(state.VertexBuffers(0U, 1U, &one));
}

TEST(
  GalRepeatedState,
  IndexBufferFieldsAndNull
)
{
  RepeatedState state;
  RepeatedState::IndexBinding index{0x4000U, 1200U, 57U};
  EXPECT_FALSE(state.IndexBuffer(&index));
  EXPECT_TRUE(state.IndexBuffer(&index));
  index.format = 42U; // 16-bit to 32-bit indices in the same buffer
  EXPECT_FALSE(state.IndexBuffer(&index));
  index.bytes = 2400U;
  EXPECT_FALSE(state.IndexBuffer(&index));
  index.location = 0x4004U;
  EXPECT_FALSE(state.IndexBuffer(&index));
  EXPECT_TRUE(state.IndexBuffer(&index));
  EXPECT_FALSE(state.IndexBuffer(nullptr));
  EXPECT_FALSE(state.IndexBuffer(nullptr));
  EXPECT_FALSE(state.IndexBuffer(&index));
}

TEST(
  GalRepeatedState,
  ViewportAndScissorFollowOnlyOne
)
{
  RepeatedState state;
  const RepeatedState::Viewport full{0.0f, 0.0f, 1920.0f, 1080.0f, 0.0f, 1.0f};
  RepeatedState::Viewport half = full;
  half.width = 960.0f;
  EXPECT_FALSE(state.Viewports(1U, &full));
  EXPECT_TRUE(state.Viewports(1U, &full));
  EXPECT_FALSE(state.Viewports(1U, &half));
  EXPECT_FALSE(state.Viewports(1U, &full));
  // Several viewports, none, or null: passed on, and the one held is no longer known.
  EXPECT_FALSE(state.Viewports(2U, &full));
  EXPECT_FALSE(state.Viewports(1U, &full));
  EXPECT_FALSE(state.Viewports(0U, &full));
  EXPECT_FALSE(state.Viewports(1U, &full));
  EXPECT_FALSE(state.Viewports(1U, nullptr));
  EXPECT_FALSE(state.Viewports(1U, &full));
  EXPECT_TRUE(state.Viewports(1U, &full));
  // Depth range is part of it.
  RepeatedState::Viewport reversed = full;
  reversed.minDepth = 1.0f;
  reversed.maxDepth = 0.0f;
  EXPECT_FALSE(state.Viewports(1U, &reversed));

  const RepeatedState::Scissor whole{0, 0, 1920, 1080};
  RepeatedState::Scissor corner{0, 0, 100, 100};
  EXPECT_FALSE(state.Scissors(1U, &whole));
  EXPECT_TRUE(state.Scissors(1U, &whole));
  EXPECT_FALSE(state.Scissors(1U, &corner));
  corner.left = -5;
  EXPECT_FALSE(state.Scissors(1U, &corner));
  EXPECT_TRUE(state.Scissors(1U, &corner));
  EXPECT_FALSE(state.Scissors(2U, &corner));
  EXPECT_FALSE(state.Scissors(1U, &corner));
  EXPECT_FALSE(state.Scissors(1U, nullptr));
  EXPECT_FALSE(state.Scissors(1U, &corner));
}

TEST(
  GalRepeatedState,
  BlendFactorComparesBitsAndNullForgets
)
{
  RepeatedState state;
  const float half[4]{0.5f, 0.5f, 0.5f, 0.5f};
  float other[4]{0.5f, 0.5f, 0.5f, 0.25f};
  EXPECT_FALSE(state.BlendFactor(half));
  EXPECT_TRUE(state.BlendFactor(half));
  EXPECT_FALSE(state.BlendFactor(other));
  EXPECT_FALSE(state.BlendFactor(half));
  // Positive and negative zero differ in bits: passed on rather than taken as equal.
  const float zero[4]{0.0f, 0.0f, 0.0f, 0.0f};
  const float negativeZero[4]{-0.0f, 0.0f, 0.0f, 0.0f};
  EXPECT_FALSE(state.BlendFactor(zero));
  EXPECT_FALSE(state.BlendFactor(negativeZero));
  // The same not-a-number bits twice are the same call.
  other[0] = std::numeric_limits<float>::quiet_NaN();
  EXPECT_FALSE(state.BlendFactor(other));
  EXPECT_TRUE(state.BlendFactor(other));
  // Null asks for the API's default factor: passed on, nothing held.
  EXPECT_FALSE(state.BlendFactor(nullptr));
  EXPECT_FALSE(state.BlendFactor(other));
}
