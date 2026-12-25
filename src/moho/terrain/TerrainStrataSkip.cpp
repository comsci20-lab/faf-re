// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/terrain/TerrainStrataSkip.h"

#include <algorithm>

#include "scfa/core/utils/Logging.h"
#include "moho/console/CConCommand.h"
#include "moho/render/d3d/CD3DDevice.h"
#include "moho/render/d3d/CD3DDeviceResources.h"
#include "platform/PlatformDefines.h"

namespace moho::terrain
{
  namespace
  {
    int ren_TerrainStrataSkip = -1;

    TConVar<int> gTConVar_ren_TerrainStrataSkip(
      "ren_TerrainStrataSkip",
      "Direct3D 12 and Vulkan: 1 the ground reads only the texture layers that show at a pixel (by the map's masks); "
      "the picture is the same. 0 it reads every layer everywhere, as shipped. -1 (auto, the default): 1, but 0 on "
      "Android, as a Mali-G77 takes longer with it. 2 checks 1: a layer that was skipped would glare if it were seen. "
      "Rebuilds the terrain effect when changed.",
      &ren_TerrainStrataSkip
    );

    bool gBuiltKnown = false; // terrain.fx was built at least once
    int gBuiltWanted = 0;     // what it was built for
  } // namespace

  int StrataSkipWanted()
  {
#if SCFA_PLATFORM_ANDROID // a Mali-G77 takes 0.2 to 0.9 ms a frame longer with it
    constexpr int kAutomatic = 0;
#else
    constexpr int kAutomatic = 1;
#endif
    return ren_TerrainStrataSkip < 0 ? kAutomatic : std::min(ren_TerrainStrataSkip, 2);
  }

  void SetStrataSkipBuilt(
    const int wanted
  )
  {
    gBuiltKnown = true;
    gBuiltWanted = wanted;
  }

  bool ApplyStrataSkipLive()
  {
    if (!gBuiltKnown || gBuiltWanted == StrataSkipWanted()) {
      return false;
    }
    CD3DDevice* const device = D3D_GetDevice();
    ID3DDeviceResources* const resources = device != nullptr ? device->GetResources() : nullptr;
    if (resources == nullptr) {
      return false;
    }
    gBuiltWanted = StrataSkipWanted(); // first: a failed rebuild must not repeat every frame
    const bool rebuilt = static_cast<CD3DDeviceResources*>(resources)->ReloadEffectNamed("terrain");
    scfa::Logf(
      "Terrain layers: terrain.fx rebuilt for ren_TerrainStrataSkip %d (%s)",
      gBuiltWanted,
      rebuilt ? "ok" : "the effect could not be rebuilt"
    );
    return rebuilt;
  }
} // namespace moho::terrain
