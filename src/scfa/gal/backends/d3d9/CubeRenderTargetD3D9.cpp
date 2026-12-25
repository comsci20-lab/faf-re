// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/gal/backends/d3d9/D3D9Private.h"

namespace scfa::gal
{

  /**
   * An empty cube render target.
   */
  CubeRenderTargetD3D9::CubeRenderTargetD3D9()
    : context_()
    , cubeTexture_(nullptr)
    , faceSurfaces_{}
  {}

  /**
   * Wraps `cubeTexture` as a cube render target of `context`.
   */
  CubeRenderTargetD3D9::CubeRenderTargetD3D9(
    const CubeRenderTargetContext* const context,
    IDirect3DCubeTexture9* const cubeTexture
  )
    : context_()
    , cubeTexture_(nullptr)
    , faceSurfaces_{}
  {
    SetTexture(context, cubeTexture);
  }

  /**
   * Releases the face surfaces and the texture.
   */
  CubeRenderTargetD3D9::~CubeRenderTargetD3D9()
  {
    Reset();
  }

  /**
   * Releases the six face surfaces, then the cube texture, and empties the
   * context.
   */
  void CubeRenderTargetD3D9::Reset()
  {
    for (IDirect3DSurface9*& faceSurface : faceSurfaces_) {
      SafeRelease(faceSurface);
    }
    std::memset(faceSurfaces_, 0, sizeof(faceSurfaces_));

    SafeRelease(cubeTexture_);
    context_ = CubeRenderTargetContext();
  }

  /**
   * Takes `cubeTexture` over as the target of `context` and holds the top
   * level of each face. Undoes itself if that throws.
   */
  void CubeRenderTargetD3D9::SetTexture(
    const CubeRenderTargetContext* const context,
    IDirect3DCubeTexture9* const cubeTexture
  )
  {
    Reset();
    context_ = *context;
    cubeTexture_ = cubeTexture;
    try {
      for (int face = 0; face < kCubeFaceCount; ++face) {
        cubeTexture_->GetCubeMapSurface(static_cast<D3DCUBEMAP_FACES>(face), 0U, &faceSurfaces_[face]);
      }
    } catch (...) {
      Reset();
      throw;
    }
  }

  /**
   * Returns the target's context.
   */
  CubeRenderTargetContext* CubeRenderTargetD3D9::GetContext()
  {
    return &context_;
  }

  /**
   * Returns the top-level surface of `face`. Only the upper bound is checked.
   */
  IDirect3DSurface9* CubeRenderTargetD3D9::GetSurface(
    const int face
  ) const
  {
    if (face >= kCubeFaceCount) {
      ThrowGalError("CubeRenderTargetD3D9.cpp", 104, "cube face index not valid");
    }

    return faceSurfaces_[face];
  }

  /**
   * Returns the cube texture.
   */
  IDirect3DCubeTexture9* CubeRenderTargetD3D9::GetTexture() const
  {
    return cubeTexture_;
  }
} // namespace scfa::gal
