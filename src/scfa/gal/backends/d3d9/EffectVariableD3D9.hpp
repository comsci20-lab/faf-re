// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <d3dx9effect.h>

#include <memory>
#include <memory>
#include "scfa/gal/EffectVariable.hpp"
#include "legacy/containers/String.h"

namespace scfa::gal
{
  class EffectD3D9;

  /**
   * One effect parameter. Like the technique wrapper it holds its effect
   * weakly and locks it on every call.
   */
  class EffectVariableD3D9 : public EffectVariable
  {
  public:
    /**
     * Keeps `name`, a weak reference to `effect` and the parameter handle; throws "invalid effect specified" (line 37)
     * when the effect is already gone.
     */
    EffectVariableD3D9(const char* name, std::shared_ptr<EffectD3D9> effect, D3DXHANDLE handle);

    /**
     * Nothing of its own: the weak effect reference and the name go as
     * members, then the `EffectVariable` base.
     */
    ~EffectVariableD3D9() override;

    /**
     * Returns the parameter name.
     */
    fa::string* GetName() override;

    /**
     * Binds a cube render target's texture to this parameter (a null
     * target unbinds it).
     */
    void SetCubeRenderTarget(std::shared_ptr<CubeRenderTarget> cubeTarget) override;

    /**
     * Binds a colour render target's texture to this parameter (a null
     * target unbinds it).
     */
    void SetRenderTarget(std::shared_ptr<RenderTarget> renderTarget) override;

    /**
     * Binds a texture (2D, volume or cube) to this parameter.
     */
    void SetTexture(std::shared_ptr<Texture> texture) override;

    /**
     * `ID3DXEffect::SetMatrix` on this parameter.
     */
    void SetMatrix4x4(const Matrix* matrix) override;

    /**
     * `ID3DXEffect::SetFloatArray` on this parameter.
     */
    void SetFloatArray(std::uint32_t count, const float* values) override;

    /**
     * `ID3DXEffect::SetVector` on this parameter.
     */
    void SetVector(const float* vector4) override;

    /**
     * `ID3DXEffect::SetValue` on this parameter.
     */
    void SetValue(const void* data, std::uint32_t byteCount) override;

    /**
     * `ID3DXEffect::SetFloat` on this parameter.
     */
    void SetFloat(float value) override;

    /**
     * `ID3DXEffect::SetInt` on this parameter.
     */
    void SetInt(int value) override;

    /**
     * `ID3DXEffect::SetBool` on this parameter.
     */
    void SetBool(bool value) override;

    /**
     * `ID3DXEffect::SetMatrixArray` on this parameter.
     */
    void SetMatrixArray(std::uint32_t count, const Matrix* matrices) override;

    /**
     * `ID3DXEffect::SetVectorArray` on this parameter -- handed the address
     * of the `vectors4` parameter itself, not its value (see the body).
     */
    void SetVectorArray(std::uint32_t count, const float* vectors4) override;

    /**
     * Reads the parameter's bool annotation `annotationName`.
     */
    bool GetAnnotationBool(bool* outValue, const fa::string& annotationName) override;

    /**
     * Reads the parameter's int annotation `annotationName`.
     */
    bool GetAnnotationInt(int* outValue, const fa::string& annotationName) override;

    /**
     * Reads the parameter's float annotation `annotationName`.
     */
    bool GetAnnotationFloat(float* outValue, const fa::string& annotationName) override;

    /**
     * Reads the parameter's string annotation `annotationName`.
     */
    bool GetAnnotationString(fa::string* outValue, const fa::string& annotationName) override;

  public:
    fa::string name_;
    std::weak_ptr<EffectD3D9> effect_;
    D3DXHANDLE handle_ = nullptr;
  };
} // namespace scfa::gal
