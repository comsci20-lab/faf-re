// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Tests the `/NUMA` node search (src/moho/sim/NumaNodeSearch.h) with the processor counts the POSIX shim
// reports on large hosts (issue #639).
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include <gtest/gtest.h>

#include "moho/sim/NumaNodeSearch.h"

namespace
{
  /**
   * Answers like the POSIX shim: every processor is on node 0, whose mask is every CPU the system has.
   * Aborts once the search asks about more processors than a node mask can hold, so a search that never
   * ends fails the test instead of hanging it (the tests build without exceptions).
   */
  struct ShimTopology
  {
    std::uint64_t systemMask = 0;
    int nodeQueries = 0;

    bool Node(
      std::uint8_t,
      std::uint8_t* const node
    )
    {
      if (++nodeQueries > static_cast<int>(moho::kNumaSearchMaxProcessors)) {
        std::fprintf(stderr, "node search walked past %u processors\n", moho::kNumaSearchMaxProcessors);
        std::abort();
      }
      *node = 0;
      return true;
    }

    bool Mask(
      const std::uint8_t node,
      std::uint64_t* const mask
    ) const
    {
      if (node != 0) {
        return false;
      }
      *mask = systemMask;
      return true;
    }
  };

  std::uint64_t Search(
    ShimTopology& topology,
    const std::uint32_t processors,
    const std::uint64_t processAffinity
  )
  {
    const auto nodeOf = [&](const std::uint8_t processor, std::uint8_t* const node) {
      return topology.Node(processor, node);
    };
    const auto maskOf = [&](const std::uint8_t node, std::uint64_t* const mask) {
      return topology.Mask(node, mask);
    };
    return moho::FindNumaNodeMask(processors, processAffinity, nodeOf, maskOf);
  }
} // namespace

TEST(
  NumaNodeSearch,
  EndsOnLargeHostWhenOnlyHighCpusAreAllowed
)
{
  for (const std::uint32_t processors : {256u, 300u, 512u}) {
    ShimTopology topology{~std::uint64_t{0}};
    EXPECT_EQ(Search(topology, processors, std::uint64_t{1} << 32), 0u) << processors << " CPUs";
    EXPECT_EQ(topology.nodeQueries, 64) << processors << " CPUs";
  }
}

TEST(
  NumaNodeSearch,
  FindsTheNodeOfTheFirstAllowedCpu
)
{
  ShimTopology topology{~std::uint64_t{0}};
  EXPECT_EQ(Search(topology, 256, 0xF0), 0xF0u);
  EXPECT_EQ(topology.nodeQueries, 1);
}

TEST(
  NumaNodeSearch,
  SmallHostsWalkEveryProcessor
)
{
  // 64 CPUs and fewer, what Windows reports per group: each processor is asked
  // once.
  ShimTopology topology{0xFF};
  EXPECT_EQ(Search(topology, 8, std::uint64_t{1} << 32), 0u);
  EXPECT_EQ(topology.nodeQueries, 8);
}

TEST(
  NumaNodeSearch,
  SkipsProcessorsWithoutANode
)
{
  ShimTopology topology{0x0F};
  // Processors 0 and 1 report no node (0xFF), as GetNumaProcessorNode does for one it doesn't know.
  const auto nodeOf = [&](const std::uint8_t processor, std::uint8_t* const node) {
    *node = processor < 2 ? 0xFF : 0;
    ++topology.nodeQueries;
    return true;
  };
  const auto maskOf = [&](const std::uint8_t node, std::uint64_t* const mask) {
    return topology.Mask(node, mask);
  };
  const std::uint64_t found = moho::FindNumaNodeMask(4, 0x0C, nodeOf, maskOf);
  EXPECT_EQ(found, 0x0Cu);
  EXPECT_EQ(topology.nodeQueries, 3);
}
