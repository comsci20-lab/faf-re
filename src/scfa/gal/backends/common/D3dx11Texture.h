// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: the one call of D3DX11's texture loader, for the Direct3D 11
// backend and ImageCodec. Windows only.

#include <cstddef>

#include <d3d11.h>
// D3DX11 (DirectX SDK, June 2010): only the declarations come from the
// header; the exports are linked at run time from d3dx11_43.dll.
#include <d3dx11tex.h>

namespace scfa::gal::imaging
{
  /**
   * `createTexture`, which is d3dx11_43.dll's D3DX11CreateTextureFromMemory. The 64-bit DLL reads through a wild
   * pointer while it makes the mip levels of a few pictures, among them the original game's EnvCube_Scx1Proto02.dds:
   * DirectXTex decodes those, into the texture `loadInfo` asks for (null: D3DX11's defaults). The DLL has filled its
   * `pSrcInfo` by then.
   */
  HRESULT CreateTextureFromMemory(
    decltype(&::D3DX11CreateTextureFromMemory) createTexture,
    ID3D11Device* device,
    const void* data,
    std::size_t bytes,
    D3DX11_IMAGE_LOAD_INFO* loadInfo,
    ID3D11Resource** outTexture
  );
} // namespace scfa::gal::imaging
