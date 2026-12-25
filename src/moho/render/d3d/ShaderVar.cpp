// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/d3d/ShaderVar.h"

#include <cstddef>
#include <cstdint>

#include "scfa/gal/Error.hpp"
#include "scfa/gal/Effect.hpp"
#include "scfa/gal/EffectVariable.hpp"
// The Direct3D 9 backend is Windows-only (the Linux client, issue #255).
#if SCFA_PLATFORM_WINDOWS
#include "scfa/gal/backends/d3d9/TextureD3D9.hpp"
#endif
#include "moho/misc/ID3DDeviceResources.h"
#include "moho/render/ID3DRenderTarget.h"
#include "moho/render/ID3DTextureSheet.h"
#include "moho/render/d3d/CD3DDevice.h"
#include "moho/render/textures/CD3DDynamicTextureSheet.h"

namespace moho
{
  // The six globals below are defined ahead of the bootstrap objects further
  // down in this file: C++ constructs a translation unit's namespace-scope
  // objects in definition order, so each one is default-constructed before
  // its registrar runs `RegisterShaderVar` on it. No other translation unit
  // reads them during static initialization.

  /**
   * The prim-batcher `CompositeMatrix` shader-var.
   */
  ShaderVar shaderVarPrimBatcherCompositeMatrix;

  /**
   * The prim-batcher `Texture1` shader-var.
   */
  ShaderVar shaderVarPrimBatcherTexture1;

  /**
   * The prim-batcher `AlphaMultiplier` shader-var.
   */
  ShaderVar shaderVarPrimBatcherAlphaMultiplier;

  ShaderVar shaderVarPrimBatcherMsdfPixelRange;

  /**
   * The prim-batcher `time` shader-var.
   */
  ShaderVar shaderVarPrimBatcherTime;

  /**
   * The terrain `HeightScale` shader-var, bound by every TerrainCommon fidelity
   * class's Func3 override.
   */
  ShaderVar shaderVarTerrainHeightScale;

  /**
   * The terrain `Time` shader-var, bound next to `shaderVarTerrainHeightScale`.
   */
  ShaderVar shaderVarTerrainTime;
} // namespace moho

namespace
{
  [[nodiscard]] moho::CD3DEffect* ResolveOwnerEffect(
    const moho::ShaderVar& shaderVar
  ) noexcept
  {
    return shaderVar.mEffectLink.GetObjectPtr();
  }

  /**
   * Rebinds one shader-var attached-link lane to a new owner effect, updating
   * intrusive list linkage on both detach and attach paths.
   */
  moho::ShaderVar& RelinkShaderVarEffect(
    moho::ShaderVar& shaderVar,
    moho::CD3DEffect* const effect
  ) noexcept
  {
    shaderVar.mEffectLink.ResetFromObject(effect);
    return shaderVar;
  }

  struct PrimBatcherShaderVarBootstrap
  {
    PrimBatcherShaderVarBootstrap()
    {
      moho::register_ShaderVarPrimBatcherCompositeMatrix();
      moho::register_ShaderVarPrimBatcherTexture1();
      moho::register_ShaderVarPrimBatcherAlphaMultiplier();
      moho::register_ShaderVarPrimBatcherTime();
      moho::register_ShaderVarPrimBatcherMsdfPixelRange();
    }
  };

  [[maybe_unused]] PrimBatcherShaderVarBootstrap gPrimBatcherShaderVarBootstrap;

  struct TerrainCommonShaderVarBootstrap
  {
    TerrainCommonShaderVarBootstrap()
    {
      moho::register_ShaderVarTerrainHeightScale();
      moho::register_ShaderVarTerrainTime();
    }
  };

  [[maybe_unused]] TerrainCommonShaderVarBootstrap gTerrainCommonShaderVarBootstrap;
} // namespace

namespace moho
{
  /**
   * Initializes one shader-var slot with variable/effect-file names and clears
   * effect/effect-variable link state.
   */
  ShaderVar* RegisterShaderVar(
    const char* const variableName,
    ShaderVar* const shaderVar,
    const char* const effectFileName
  )
  {
    if (shaderVar == nullptr) {
      return nullptr;
    }

    const char* const safeVariableName = (variableName != nullptr) ? variableName : "";
    const char* const safeEffectFileName = (effectFileName != nullptr) ? effectFileName : "";

    shaderVar->mVariableName.tidy(true, 0U);
    shaderVar->mVariableName.assign_owned(safeVariableName);

    shaderVar->mEffectFileName.tidy(true, 0U);
    shaderVar->mEffectFileName.assign_owned(safeEffectFileName);

    shaderVar->mEffectLink.ClearLinkState();
    shaderVar->mEffectVariable.reset();
    return shaderVar;
  }

  /**
   * Ensures this shader-var is attached to one loaded effect, resolves the effect-variable lane on first attach, and
   * reports availability.
   */
  bool ShaderVar::Exists()
  {
    if (ResolveOwnerEffect(*this) != nullptr) {
      return mEffectVariable.get() != nullptr;
    }

    if (!mEffectFileName.empty()) {
      CD3DDevice* const device = D3D_GetDevice();
      if (device != nullptr) {
        ID3DDeviceResources* const resources = device->GetResources();
        RelinkShaderVarEffect(*this, resources != nullptr ? resources->FindEffect(mEffectFileName.c_str()) : nullptr);
      }
    }

    CD3DEffect* const effect = ResolveOwnerEffect(*this);
    if (effect == nullptr) {
      return false;
    }

    std::shared_ptr<scfa::gal::Effect> baseEffect = effect->GetBaseEffect();
    try {
      mEffectVariable = baseEffect->GetVariable(mVariableName.c_str());
    } catch (const scfa::gal::Error&) {
      // Added in our engine implementation: a rebuilt effect may lack the variable its predecessor had, and the
      // handle kept from that one must not answer for it.
      mEffectVariable.reset();
      return false;
    }
    return mEffectVariable.get() != nullptr;
  }

  /**
   * Resolves this shader-var if needed and pushes one optional texture handle
   * into the bound effect-variable lane.
   */
  ShaderVar* ShaderVar::GetTexture(
    const std::shared_ptr<ID3DTextureSheet>& textureSheet
  )
  {
    if (Exists()) {
      ID3DTextureSheet::TextureHandle textureHandle{};
      if (textureSheet != nullptr) {
        textureSheet->GetTexture(textureHandle);
      }
      mEffectVariable->SetTexture(textureHandle);
    }

    return this;
  }

  /**
   * Resolves this shader-var if needed, asks the render target for its GAL surface and binds that surface to the effect
   * variable. A null render target binds an empty surface handle.
   */
  ShaderVar* ShaderVar::SetRenderTargetTexture(
    const std::shared_ptr<ID3DRenderTarget>& renderTarget
  )
  {
    if (Exists()) {
      ID3DRenderTarget::SurfaceHandle surfaceHandle{};
      if (renderTarget != nullptr) {
        renderTarget->GetSurface(surfaceHandle);
      }
      mEffectVariable->SetRenderTarget(surfaceHandle);
    }

    return this;
  }

  /**
   * Guards on `Exists()` and forwards one float value to the bound
   * effect variable.
   */
  ShaderVar* ShaderVar::SetFloat(
    const float value
  )
  {
    if (Exists()) {
      mEffectVariable->SetFloat(value);
    }
    return this;
  }

  /**
   * Guards on `Exists()` and forwards one 4x4 matrix pointer to the bound
   * effect variable.
   */
  ShaderVar* ShaderVar::SetMatrix4x4(
    const scfa::gal::Matrix* const matrix
  )
  {
    if (Exists()) {
      mEffectVariable->SetMatrix4x4(matrix);
    }
    return this;
  }

  /**
   * Releases the cached effect-variable handle, detaches from the owning
   * effect's attached-link list, and clears both cached strings.
   */
  ShaderVar::~ShaderVar()
  {
    mEffectVariable.reset();
    RelinkShaderVarEffect(*this, nullptr);

    mEffectFileName.tidy(true, 0U);
    mVariableName.tidy(true, 0U);
  }

  /**
   * Registers the prim-batcher `CompositeMatrix` shader-var.
   */
  void register_ShaderVarPrimBatcherCompositeMatrix()
  {
    RegisterShaderVar("CompositeMatrix", &shaderVarPrimBatcherCompositeMatrix, "primbatcher");
  }

  /**
   * Registers the prim-batcher `Texture1` shader-var.
   */
  void register_ShaderVarPrimBatcherTexture1()
  {
    RegisterShaderVar("Texture1", &shaderVarPrimBatcherTexture1, "primbatcher");
  }

  /**
   * Registers the prim-batcher `AlphaMultiplier` shader-var.
   */
  void register_ShaderVarPrimBatcherAlphaMultiplier()
  {
    RegisterShaderVar("AlphaMultiplier", &shaderVarPrimBatcherAlphaMultiplier, "primbatcher");
  }

  /**
   * Registers the prim-batcher `time` shader-var (unlike its
   * `CompositeMatrix`/`Texture1`/ `AlphaMultiplier` siblings).
   */
  void register_ShaderVarPrimBatcherTime()
  {
    RegisterShaderVar("time", &shaderVarPrimBatcherTime, "primbatcher");
  }

  void register_ShaderVarPrimBatcherMsdfPixelRange()
  {
    RegisterShaderVar("MsdfPixelRange", &shaderVarPrimBatcherMsdfPixelRange, "primbatcher");
  }

  /**
   * Registers the terrain height-scale shader-var. `terrain.fx` (effects.nx2) declares the parameter as
   * `float HeightScale;` with no prefix, confirming this by the shipped asset too.
   */
  void register_ShaderVarTerrainHeightScale()
  {
    RegisterShaderVar("HeightScale", &shaderVarTerrainHeightScale, "terrain");
  }

  /**
   * Registers the terrain time shader-var.
   */
  void register_ShaderVarTerrainTime()
  {
    RegisterShaderVar("Time", &shaderVarTerrainTime, "terrain");
  }

  /**
   * The glow-copy strength CBloomRenderer::DoBloom binds (then reads
   * .effectVar.var).
   *
   * Declared extern where it is used but defined nowhere, so the /FORCE link
   * bound it to a null and DoBloom faulted calling Exists() on it.
   */
  ShaderVar shaderVarFrameGlowCopyAdd;

  /**
   * Registers `shaderVarFrameGlowCopyAdd` under the HLSL name `"GlowCopyAdd"` in the `"frame"` effect scope -- the
   * registration `DoBloom`'s `shaderVarFrameGlowCopyAdd.Exists()` check depends on.
   */
  void register_ShaderVarFrameGlowCopyAdd()
  {
    RegisterShaderVar("GlowCopyAdd", &shaderVarFrameGlowCopyAdd, "frame");
  }

  namespace
  {
    struct FrameGlowCopyAddShaderVarBootstrap
    {
      FrameGlowCopyAddShaderVarBootstrap()
      {
        moho::register_ShaderVarFrameGlowCopyAdd();
      }
    };

    [[maybe_unused]] FrameGlowCopyAddShaderVarBootstrap gFrameGlowCopyAddShaderVarBootstrap;
  } // namespace

} // namespace moho
