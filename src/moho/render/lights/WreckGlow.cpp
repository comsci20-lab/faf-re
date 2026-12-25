// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/lights/WreckGlowPatch.h"

#include "scfa/core/utils/Logging.h"
#include "moho/console/CConCommand.h"
#include "moho/render/d3d/CD3DDevice.h"
#include "moho/render/d3d/CD3DDeviceResources.h"

namespace moho::lights
{
  int ren_WreckGlow = 0;

  static TConVar<int> gTConVar_ren_WreckGlow(
    "ren_WreckGlow",
    "Fresh wrecks glow orange along their burnt cracks and cool to dark in about nine seconds (1); 0 off, the "
    "default. "
    "mesh.fx is built again when it changes (Direct3D 11, 12, Vulkan)",
    &ren_WreckGlow
  );

  namespace
  {
    bool gBuilt = false;
    bool gBuiltWanted = false;
  } // namespace

  void SetWreckGlowBuilt(
    const bool wanted
  )
  {
    gBuilt = true;
    gBuiltWanted = wanted;
  }

  bool ApplyWreckGlowLive()
  {
    const bool wanted = ren_WreckGlow != 0;
    if (!gBuilt || wanted == gBuiltWanted) {
      return false;
    }
    CD3DDevice* const device = D3D_GetDevice();
    ID3DDeviceResources* const resources = device != nullptr ? device->GetResources() : nullptr;
    if (resources == nullptr) {
      return false;
    }
    gBuiltWanted = wanted; // first: a failed rebuild must not repeat every frame
    const bool rebuilt = static_cast<CD3DDeviceResources*>(resources)->ReloadEffectNamed("mesh");
    scfa::Logf(
      "Wreck glow: mesh.fx rebuilt %s it (%s)",
      wanted ? "with" : "without",
      rebuilt ? "ok" : "the effect could not be rebuilt"
    );
    return rebuilt;
  }
} // namespace moho::lights
