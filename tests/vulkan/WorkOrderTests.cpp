// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: which work on a buffer goes before a recording (VulkanWorkOrder.h).
#include "scfa/gal/backends/vulkan/VulkanWorkOrder.h"

#include <gtest/gtest.h>

namespace
{
  using scfa::gal::vulkan::BufferOrder;

  TEST(
    VulkanWorkOrder,
    AheadUntilTheRecordingTouchesTheBuffer
  )
  {
    BufferOrder buffer;
    EXPECT_TRUE(buffer.MayGoAhead(1U));
    EXPECT_FALSE(buffer.WorkAhead(1U));
    EXPECT_TRUE(buffer.MayGoAhead(1U));
    buffer.WorkInOrder(1U);
    // The draw has to see what was there when it was recorded.
    EXPECT_FALSE(buffer.MayGoAhead(1U));
  }

  TEST(
    VulkanWorkOrder,
    WorkAheadWaitsForEarlierWorkAhead
  )
  {
    BufferOrder buffer;
    EXPECT_FALSE(buffer.WorkAhead(1U));
    EXPECT_TRUE(buffer.WorkAhead(1U));
    EXPECT_TRUE(buffer.WorkAhead(1U));
    EXPECT_FALSE(buffer.WorkAhead(2U));
  }

  TEST(
    VulkanWorkOrder,
    EachRecordingBeginsAnew
  )
  {
    BufferOrder buffer;
    buffer.WorkInOrder(1U);
    EXPECT_TRUE(buffer.MayGoAhead(2U));
    buffer.WorkInOrder(2U);
    EXPECT_FALSE(buffer.MayGoAhead(2U));
    EXPECT_TRUE(buffer.MayGoAhead(3U));
  }
} // namespace
