// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: see TerrainTessellation.h.

#include "moho/terrain/TerrainTessellation.h"

#include "scfa/gal/Device.hpp"
#include "scfa/gal/GpuDriven.h"
#include "moho/render/d3d/CD3DDevice.h"
#include "moho/render/d3d/CD3DDeviceResources.h"

#include <array>
#include <cctype>
#include <cstdio>
#include <string>
#include <string_view>

#include "scfa/core/utils/Logging.h"
#include "moho/render/d3d/ShaderVar.h"
#include "moho/terrain/StratumMaterial.h"
#include "moho/terrain/TerrainShaderVars.h"

namespace moho
{
  namespace
  {
    struct TessellationShaderVars
    {
      TessellationShaderVars()
      {
        RegisterShaderVar("TerrainTessLayers0", &layers[0], "terrain");
        RegisterShaderVar("TerrainTessLayers1", &layers[1], "terrain");
        RegisterShaderVar("TerrainTessLayers2", &layers[2], "terrain");
      }

      ShaderVar layers[3];
    };

    [[nodiscard]] TessellationShaderVars& Vars()
    {
      static TessellationShaderVars vars;
      return vars;
    }

    [[nodiscard]] bool Mentions(
      const std::string& name,
      const std::initializer_list<std::string_view> words
    )
    {
      for (const std::string_view word : words) {
        if (name.contains(word)) {
          return true;
        }
      }
      return false;
    }

  } // namespace

  float TERRAIN_LayerRelief(
    const fa::string& path
  )
  {
    std::string name(path.c_str());
    const std::size_t slash = name.find_last_of("/\\");
    if (slash != std::string::npos) {
      name.erase(0U, slash + 1U);
    }
    if (name.empty()) {
      return 0.0f;
    }
    for (char& character : name) {
      character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
    }
    const bool plant =
      Mentions(name, {"grass", "moss", "leaf", "leaves", "flower", "foliage", "fern", "clover", "lawn", "vine"});
    const bool hard =
      Mentions(name, {"rock",    "cliff",  "stone",  "gravel", "pebble",  "sand", "dirt",   "mud",      "soil",
                      "crack",   "crater", "lava",   "rubble", "boulder", "dune", "desert", "ash",      "slate",
                      "granite", "basalt", "scorch", "earth",  "ground",  "road", "path",   "concrete", "debris"});
    if (hard && !plant) {
      return 1.0f;
    }
    if (plant && !hard) {
      return 0.0f;
    }
    return 0.5f;
  }

  void TERRAIN_SetTessellationLayers(
    const StratumMaterial& strata
  )
  {
    TessellationShaderVars& vars = Vars();
    if (!vars.layers[0].Exists()) {
      return; // terrain.fx without terrain_tess.fx
    }
    const std::array<const CStratumMaterial*, 9> layers = {
      &strata.mLowerAlbedoTexture,
      &strata.mStratum0AlbedoTexture,
      &strata.mStratum1AlbedoTexture,
      &strata.mStratum2AlbedoTexture,
      &strata.mStratum3AlbedoTexture,
      &strata.mStratum4AlbedoTexture,
      &strata.mStratum5AlbedoTexture,
      &strata.mStratum6AlbedoTexture,
      &strata.mStratum7AlbedoTexture,
    };
    float values[12]{};
    for (std::size_t index = 0U; index < layers.size(); ++index) {
      values[index] = TERRAIN_LayerRelief(layers[index]->mPath);
    }
    SetShaderVarMem(vars.layers[0], 4U, values);
    SetShaderVarMem(vars.layers[1], 4U, values + 4);
    SetShaderVarMem(vars.layers[2], 4U, values + 8);

    // Once per map: which layers got relief.
    static std::string logged;
    std::string summary;
    for (std::size_t index = 0U; index < layers.size(); ++index) {
      if (!layers[index]->mPath.empty()) {
        char item[32]{};
        std::snprintf(
          item,
          sizeof(item),
          " %s=%.1f",
          index == 0U ? "lower" : ("s" + std::to_string(index - 1U)).c_str(),
          values[index]
        );
        summary += item;
        summary += " (";
        summary += layers[index]->mPath.c_str();
        summary += ")";
      }
    }
    if (summary != logged) {
      logged = summary;
      scfa::Logf("terrain: tessellation relief per layer:%s", summary.c_str());
    }
  }

  namespace
  {
    bool gBuiltKnown = false; // terrain.fx was built at least once
    bool gBuiltWith = false;  // with the tessellated techniques asked for
  } // namespace

  void TERRAIN_SetTessellationBuilt(
    const bool built
  )
  {
    gBuiltKnown = true;
    gBuiltWith = built;
  }

  bool TERRAIN_ApplyTessellationLive()
  {
    // Turned off, the effect draws its plain techniques again by itself.
    if (!gBuiltKnown || gBuiltWith || !ren_TerrainTessellation) {
      return false;
    }
    const scfa::gal::Device* const gal = scfa::gal::Device::GetInstance();
    if (gal == nullptr || (gal->GetGpuDrivenFeatures() & scfa::gal::kGpuFeatureTessellation) == 0U) {
      return false;
    }
    CD3DDevice* const device = D3D_GetDevice();
    ID3DDeviceResources* const resources = device != nullptr ? device->GetResources() : nullptr;
    if (resources == nullptr) {
      return false;
    }
    gBuiltWith = true; // first: a failed rebuild must not repeat every frame
    const bool rebuilt = static_cast<CD3DDeviceResources*>(resources)->ReloadEffectNamed("terrain");
    scfa::Logf("terrain: terrain.fx rebuilt with tessellation (%s)", rebuilt ? "ok" : "it could not be rebuilt");
    return rebuilt;
  }
} // namespace moho
