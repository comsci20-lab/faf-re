// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Which renderers a start tries (src/moho/app/RendererChoice.h, issue #1184): only those the build has.
#include "moho/app/RendererChoice.h"

#include <algorithm>
#include <vector>

#include <gtest/gtest.h>

namespace
{
  using moho::RendererByKey;
  using scfa::gal::DeviceApi;

  TEST(
    RendererChoice,
    AChoiceTheSystemDoesNotHaveIsNone
  )
  {
    for (const char* const key : {"d3d9", "d3d11", "d3d12", "auto", "", "metal"}) {
      EXPECT_EQ(RendererByKey(moho::kPosixRenderers, key), DeviceApi::Unset) << key;
    }
    EXPECT_EQ(RendererByKey(moho::kPosixRenderers, "vulkan"), DeviceApi::Vulkan);
    EXPECT_EQ(RendererByKey(moho::kWindowsRenderers, "d3d12"), DeviceApi::Direct3D12);
    EXPECT_EQ(RendererByKey(moho::kWindowsRenderers, "auto"), DeviceApi::Unset);
    EXPECT_EQ(RendererByKey(moho::kWindowsArm64Renderers, "d3d9"), DeviceApi::Unset);
    EXPECT_EQ(RendererByKey(moho::kWindowsArm64Renderers, "d3d11"), DeviceApi::Unset);
  }

  TEST(
    RendererChoice,
    AChoiceFallsBackToDirect3D9OrToTheOthers
  )
  {
    using Apis = std::vector<DeviceApi>;
    EXPECT_EQ(moho::RenderersForChoice(moho::kPosixRenderers, DeviceApi::Vulkan), (Apis{DeviceApi::Vulkan}));
    EXPECT_EQ(
      moho::RenderersForChoice(moho::kWindowsRenderers, DeviceApi::Vulkan),
      (Apis{DeviceApi::Vulkan, DeviceApi::Direct3D9})
    );
    EXPECT_EQ(moho::RenderersForChoice(moho::kWindowsRenderers, DeviceApi::Direct3D9), (Apis{DeviceApi::Direct3D9}));
    EXPECT_EQ(
      moho::RenderersForChoice(moho::kWindowsArm64Renderers, DeviceApi::Vulkan),
      (Apis{DeviceApi::Vulkan, DeviceApi::Direct3D12})
    );
    EXPECT_EQ(
      moho::RenderersForChoice(moho::kWindowsArm64Renderers, DeviceApi::Direct3D12),
      (Apis{DeviceApi::Direct3D12, DeviceApi::Vulkan})
    );
  }

  TEST(
    RendererChoice,
    AutomaticTriesEachRendererOfThisBuildOnce
  )
  {
    std::vector<DeviceApi> automatic = moho::AutomaticRenderers();
    std::vector<DeviceApi> built;
    for (const moho::Renderer& renderer : moho::kRenderers) {
      built.push_back(renderer.api);
    }
    std::ranges::sort(automatic);
    std::ranges::sort(built);
    EXPECT_EQ(automatic, built);
  }
} // namespace
