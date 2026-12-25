// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/mesh/MeshBoneEffectPatch.h"

#include "moho/console/CConCommand.h"
#include "moho/render/d3d/CD3DDevice.h"
#include "moho/render/d3d/CD3DDeviceResources.h"
#include "platform/PlatformDefines.h"
#include "scfa/core/utils/Logging.h"

namespace moho::meshbones
{
  // On where it was measured (Direct3D 11, 12 and Vulkan on Windows); the other platforms have not drawn with it yet.
#if SCFA_PLATFORM_WINDOWS
  bool ren_MeshBoneTexture = true;
#else
  bool ren_MeshBoneTexture = false;
#endif

  static TConVar<bool> gTConVar_ren_MeshBoneTexture(
    "ren_MeshBoneTexture",
    "Direct3D 11, 12 and Vulkan: a model's bones are computed once a frame and written into a texture the mesh shaders "
    "read, every pass and shadow tile reuses them and the model's vertex record, and a draw carries as many skinned "
    "models as fit it (1, the default on Windows); 0 computes and sends each draw's bones as shader constants, 80 "
    "bones to a draw. mesh.fx is built again when it changes.",
    &ren_MeshBoneTexture
  );

  namespace
  {
    bool gBuilt = false;
    bool gBuiltWanted = false;
    bool gPatched = false;
  } // namespace

  void SetPatched(
    const bool patched
  )
  {
    gPatched = patched;
  }

  std::uint32_t PlaceBones() noexcept
  {
    return gPatched ? kPlaceBones : 1u;
  }

  bool Wanted()
  {
    return ren_MeshBoneTexture;
  }

  void SetBuilt(
    const bool wanted
  )
  {
    gBuilt = true;
    gBuiltWanted = wanted;
  }

  bool ApplyLive()
  {
    if (!gBuilt || Wanted() == gBuiltWanted) {
      return false;
    }
    CD3DDevice* const device = D3D_GetDevice();
    ID3DDeviceResources* const resources = device != nullptr ? device->GetResources() : nullptr;
    if (resources == nullptr) {
      return false;
    }
    gBuiltWanted = Wanted(); // first: a failed rebuild must not repeat every frame
    const bool rebuilt = static_cast<CD3DDeviceResources*>(resources)->ReloadEffectNamed("mesh");
    scfa::Logf(
      "Mesh bones: mesh.fx rebuilt %s the bone palette texture (%s)",
      gPatched ? "with" : "without", // what the build did: a renderer that keeps the constants never patches
      rebuilt ? "ok" : "the effect could not be rebuilt"
    );
    return rebuilt;
  }
} // namespace moho::meshbones
