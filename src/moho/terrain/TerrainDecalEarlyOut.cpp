// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/terrain/TerrainDecalEarlyOut.h"

#include "scfa/core/utils/Logging.h"
#include "moho/console/CConCommand.h"
#include "moho/render/d3d/CD3DDevice.h"
#include "moho/render/d3d/CD3DDeviceResources.h"
#include "moho/terrain/TerrainStrataSkip.h"

namespace moho::terrain
{
  namespace
  {
    int ren_DecalEarlyOut = 1;

    TConVar<int> gTConVar_ren_DecalEarlyOut(
      "ren_DecalEarlyOut",
      "Direct3D 12 and Vulkan: 1 (the default) the ground's albedo decals skip their lighting in the 2 x 2 pixel "
      "blocks "
      "where they leave the ground as it is (the transparent part of each decal's rectangle); the picture is the same. "
      "0 they light every pixel they cover, as shipped. Rebuilds the terrain effect when changed.",
      &ren_DecalEarlyOut
    );

    bool gBuiltKnown = false;  // terrain.fx was built at least once
    bool gBuiltWanted = false; // what it was built for
  } // namespace

  bool DecalEarlyOutWanted()
  {
    return ren_DecalEarlyOut != 0;
  }

  void SetDecalEarlyOutBuilt(
    const bool wanted
  )
  {
    gBuiltKnown = true;
    gBuiltWanted = wanted;
  }

  bool ApplyDecalEarlyOutLive()
  {
    // The layers' switch (ren_TerrainStrataSkip) rebuilds the same effect. The rebuild takes both switches as they are
    // now, so when both changed there is nothing left to do here.
    const bool rebuiltForLayers = ApplyStrataSkipLive();
    if (!gBuiltKnown || gBuiltWanted == DecalEarlyOutWanted()) {
      return rebuiltForLayers;
    }
    CD3DDevice* const device = D3D_GetDevice();
    ID3DDeviceResources* const resources = device != nullptr ? device->GetResources() : nullptr;
    if (resources == nullptr) {
      return false;
    }
    gBuiltWanted = DecalEarlyOutWanted(); // first: a failed rebuild must not repeat every frame
    const bool rebuilt = static_cast<CD3DDeviceResources*>(resources)->ReloadEffectNamed("terrain");
    scfa::Logf(
      "Decals: terrain.fx rebuilt %s the early-out (%s)",
      gBuiltWanted ? "with" : "without",
      rebuilt ? "ok" : "the effect could not be rebuilt"
    );
    return rebuilt;
  }
} // namespace moho::terrain
