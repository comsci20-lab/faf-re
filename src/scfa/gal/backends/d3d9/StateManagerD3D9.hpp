// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include <d3dx9effect.h>

#include "scfa/gal/StateCache.h"
#include "platform/Platform.h"

namespace scfa::gal
{
  /**
   * The state manager every D3DX effect is given (`SetStateManager`, slot
   * 71): D3DX routes each state an effect pass sets through it, and it drops
   * the ones the device already holds.
   */
  class StateManagerD3D9 : public ID3DXEffectStateManager
  {
  public:
    /**
     * Binds one native D3D9 device pointer and initializes state-cache lanes.
     */
    explicit StateManagerD3D9(IDirect3DDevice9* device);

    /**
     * Supports COM-style interface negotiation for IUnknown and the
     * state-manager interface IID.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** outObject) override;

    /**
     * Increments and returns the intrusive COM-style reference count.
     */
    COM_DECLSPEC_NOTHROW ULONG STDMETHODCALLTYPE AddRef() override;

    /**
     * Decrements reference count and destroys the object when it reaches 0.
     */
    COM_DECLSPEC_NOTHROW ULONG STDMETHODCALLTYPE Release() override;

    /**
     * Forwards transform state updates directly to the D3D9 device.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE
    SetTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX* matrix) override;

    /**
     * Forwards material updates directly to the D3D9 device.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE SetMaterial(const D3DMATERIAL9* material) override;

    /**
     * Forwards indexed light updates directly to the D3D9 device.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE SetLight(DWORD index, const D3DLIGHT9* light) override;

    /**
     * Forwards indexed light enable/disable state to the D3D9 device.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE LightEnable(DWORD index, BOOL enable) override;

    /**
     * Caches a render-state value and forwards to D3D9 only when changed.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE SetRenderState(D3DRENDERSTATETYPE state, DWORD value) override;

    /**
     * Forwards stage-texture binding calls directly to the D3D9 device.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE SetTexture(DWORD stage, IDirect3DBaseTexture9* texture) override;

    /**
     * Caches per-stage texture-stage state values for stages [0,7].
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE
    SetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE type, DWORD value) override;

    /**
     * Caches per-sampler state values for samplers [0,15].
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE
    SetSamplerState(DWORD sampler, D3DSAMPLERSTATETYPE type, DWORD value) override;

    /**
     * Forwards N-patch tessellation mode directly to the backend device.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE SetNPatchMode(FLOAT numSegments) override;

    /**
     * Caches active FVF value and forwards only on change.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE SetFVF(DWORD fvf) override;

    /**
     * Caches active vertex-shader pointer and forwards only on change.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE SetVertexShader(IDirect3DVertexShader9* shader) override;

    /**
     * Forwards packed float4 constant uploads for the active vertex shader.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE
    SetVertexShaderConstantF(UINT registerIndex, const FLOAT* constantData, UINT registerCount) override;

    /**
     * Forwards packed int4 constant uploads for the active vertex shader.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE
    SetVertexShaderConstantI(UINT registerIndex, const INT* constantData, UINT registerCount) override;

    /**
     * Forwards boolean constant uploads for the active vertex shader.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE
    SetVertexShaderConstantB(UINT registerIndex, const BOOL* constantData, UINT registerCount) override;

    /**
     * Caches active pixel-shader pointer and forwards only on change.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE SetPixelShader(IDirect3DPixelShader9* shader) override;

    /**
     * Forwards packed float4 constant uploads for the active pixel shader.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE
    SetPixelShaderConstantF(UINT registerIndex, const FLOAT* constantData, UINT registerCount) override;

    /**
     * Forwards packed int4 constant uploads for the active pixel shader.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE
    SetPixelShaderConstantI(UINT registerIndex, const INT* constantData, UINT registerCount) override;

    /**
     * Forwards boolean constant uploads for the active pixel shader.
     */
    COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE
    SetPixelShaderConstantB(UINT registerIndex, const BOOL* constantData, UINT registerCount) override;

    /**
     * Tears down cache bookkeeping and vectorized cache members.
     */
    virtual ~StateManagerD3D9();

    /**
     * Bit-casts float payload and dispatches through SetRenderState.
     */
    virtual HRESULT STDMETHODCALLTYPE SetRenderStateFlt(D3DRENDERSTATETYPE state, float value);

    /**
     * Bit-casts float payload and dispatches through SetTextureStageState.
     */
    virtual HRESULT STDMETHODCALLTYPE SetTextureStageStateFlt(DWORD stage, D3DTEXTURESTAGESTATETYPE type, float value);

  protected:
    volatile LONG uses_ = 0;
    IDirect3DDevice9* device_ = nullptr;
    StateCache<_D3DRENDERSTATETYPE, unsigned int> renderStateCache_;
    StateCache<_D3DSAMPLERSTATETYPE, unsigned int> samplerStateCache_[16];
    StateCache<_D3DTEXTURESTAGESTATETYPE, unsigned int> textureStageStateCache_[8];
    IDirect3DVertexShader9* activeVertexShader_ = nullptr;
    IDirect3DPixelShader9* activePixelShader_ = nullptr;
    DWORD activeFvf_ = 0;
  };
} // namespace scfa::gal
