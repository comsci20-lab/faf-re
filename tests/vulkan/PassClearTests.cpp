// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: which clears a rendering pass begins with (VulkanPassClear.h).
#include "scfa/gal/backends/vulkan/VulkanPassClear.h"

#include <gtest/gtest.h>

namespace
{
  using scfa::gal::vulkan::CoversPass;
  using scfa::gal::vulkan::ImageContents;
  using scfa::gal::vulkan::LoadOpFor;
  using scfa::gal::vulkan::PassClear;

  TEST(
    VulkanPassClear,
    OnlyTheClearedAspectsAreNotLoaded
  )
  {
    EXPECT_EQ(LoadOpFor(nullptr, VK_IMAGE_ASPECT_COLOR_BIT), VK_ATTACHMENT_LOAD_OP_LOAD);
    // As after the fog of war (WRenViewport::RenderWorldView): the stencil alone, over a drawn world.
    PassClear clear;
    clear.aspects = VK_IMAGE_ASPECT_STENCIL_BIT;
    EXPECT_EQ(LoadOpFor(&clear, VK_IMAGE_ASPECT_COLOR_BIT), VK_ATTACHMENT_LOAD_OP_LOAD);
    EXPECT_EQ(LoadOpFor(&clear, VK_IMAGE_ASPECT_DEPTH_BIT), VK_ATTACHMENT_LOAD_OP_LOAD);
    EXPECT_EQ(LoadOpFor(&clear, VK_IMAGE_ASPECT_STENCIL_BIT), VK_ATTACHMENT_LOAD_OP_CLEAR);
  }

  TEST(
    VulkanPassClear,
    AClearOfAPartIsNoStartOfAPass
  )
  {
    EXPECT_TRUE(CoversPass({{0, 0}, {1582U, 949U}}, 1582U, 949U));
    EXPECT_FALSE(CoversPass({{0, 0}, {1582U, 900U}}, 1582U, 949U));
    EXPECT_FALSE(CoversPass({{0, 0}, {791U, 949U}}, 1582U, 949U)) << "the left view of a split screen";
    EXPECT_FALSE(CoversPass({{791, 0}, {791U, 949U}}, 1582U, 949U)) << "and the right one";
  }

  VkClearValue Depth(
    const float depth
  )
  {
    VkClearValue value{};
    value.depthStencil = {depth, 3U};
    return value;
  }

  TEST(
    VulkanPassClear,
    ADrawnImageIsLoadedAndStored
  )
  {
    ImageContents image;
    for (const bool written : {false, true, false}) {
      const auto ops = image.BeginPass(written);
      EXPECT_EQ(ops.load, VK_ATTACHMENT_LOAD_OP_LOAD);
      EXPECT_EQ(ops.store, VK_ATTACHMENT_STORE_OP_STORE);
      EXPECT_FALSE(image.OnlyNoted());
    }
  }

  TEST(
    VulkanPassClear,
    ANotedClearIsWhereTheNextPassBegins
  )
  {
    ImageContents image;
    image.Clear(Depth(1.0f));
    EXPECT_TRUE(image.OnlyNoted());
    const auto first = image.BeginPass(true);
    EXPECT_EQ(first.load, VK_ATTACHMENT_LOAD_OP_CLEAR);
    EXPECT_EQ(first.store, VK_ATTACHMENT_STORE_OP_STORE);
    EXPECT_EQ(first.cleared.depthStencil.depth, 1.0f);
    EXPECT_EQ(first.cleared.depthStencil.stencil, 3U);
    // Drawn over: the pass after it needs what is there.
    EXPECT_FALSE(image.OnlyNoted());
    EXPECT_EQ(image.BeginPass(false).load, VK_ATTACHMENT_LOAD_OP_LOAD);
  }

  TEST(
    VulkanPassClear,
    ADepthThatNoDrawUsesIsNeitherLoadedNorStored
  )
  {
    ImageContents depth;
    depth.Clear(Depth(1.0f));
    for (int pass = 0; pass < 3; ++pass) { // the overlays, the icons, the interface
      const auto ops = depth.BeginPass(false);
      EXPECT_EQ(ops.load, VK_ATTACHMENT_LOAD_OP_CLEAR);
      EXPECT_EQ(ops.store, VK_ATTACHMENT_STORE_OP_DONT_CARE);
      EXPECT_TRUE(depth.OnlyNoted());
    }
    // Then one writes it: from the clear on, and it is kept.
    const auto written = depth.BeginPass(true);
    EXPECT_EQ(written.load, VK_ATTACHMENT_LOAD_OP_CLEAR);
    EXPECT_EQ(written.store, VK_ATTACHMENT_STORE_OP_STORE);
    EXPECT_FALSE(depth.OnlyNoted());
  }

  TEST(
    VulkanPassClear,
    AStoredClearIsLostToAPassThatDropsIt
  )
  {
    ImageContents depth;
    depth.Clear(Depth(0.5f));
    depth.Stored(); // a shader read it
    EXPECT_FALSE(depth.OnlyNoted());
    // Still the clear all over, so the pass needn't load it; as it doesn't store it, the memory has it no more.
    EXPECT_EQ(depth.BeginPass(false).load, VK_ATTACHMENT_LOAD_OP_CLEAR);
    EXPECT_TRUE(depth.OnlyNoted());
    ASSERT_TRUE(depth.Cleared().has_value());
    EXPECT_EQ(depth.Cleared()->depthStencil.depth, 0.5f);
    // A copy into it ends that.
    depth.Overwritten();
    EXPECT_FALSE(depth.Cleared().has_value());
    EXPECT_EQ(depth.BeginPass(false).load, VK_ATTACHMENT_LOAD_OP_LOAD);
  }
} // namespace
