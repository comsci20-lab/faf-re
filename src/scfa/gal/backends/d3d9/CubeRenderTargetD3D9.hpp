// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include <d3d9.h>

#include "scfa/gal/CubeRenderTarget.hpp"
#include "scfa/gal/CubeRenderTargetContext.hpp"

namespace scfa::gal
{
  class CubeRenderTargetD3D9 : public CubeRenderTarget
  {
  public:
    /**
     * Initializes one empty D3D9 cube-render-target wrapper with default
     * context and cleared texture/face-surface lanes.
     */
    CubeRenderTargetD3D9();

    /**
     * Initializes cube-target state, applies one context/texture payload,
     * and acquires one face-surface handle per cube face.
     */
    CubeRenderTargetD3D9(const CubeRenderTargetContext* context, IDirect3DCubeTexture9* cubeTexture);

    /**
     * Releases the face surfaces and the texture.
     */
    ~CubeRenderTargetD3D9() override;

    /**
     * Releases the six face surfaces, then the cube texture, and empties
     * the context.
     */
    void Reset();

    /**
     * Takes `cubeTexture` over as the target of `context` and holds the
     * top level of each face; undoes itself if that throws.
     */
    void SetTexture(const CubeRenderTargetContext* context, IDirect3DCubeTexture9* cubeTexture);

    /**
     * Returns the embedded cube render-target context lane.
     */
    CubeRenderTargetContext* GetContext() override;

    /**
     * int
     *
     * Validates one cube face index and returns its retained native face surface.
     */
    IDirect3DSurface9* GetSurface(int face) const;

    /**
     * Returns the retained `IDirect3DCubeTexture9*`. Its callers are `DeviceD3D9::SaveCubeRenderTarget`
     * (the DDS dump) and the effect variable's cube-target setter, which hands it to `ID3DXEffect::SetTexture`.
     */
    IDirect3DCubeTexture9* GetTexture() const;

  public:
    CubeRenderTargetContext context_{};
    IDirect3DCubeTexture9* cubeTexture_ = nullptr;
    IDirect3DSurface9* faceSurfaces_[6]{}; // level 0 of each face
  };
} // namespace scfa::gal
