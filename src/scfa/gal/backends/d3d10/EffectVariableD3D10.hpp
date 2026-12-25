// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <d3d10.h>

#include <memory>
#include "scfa/gal/EffectVariable.hpp"
#include "legacy/containers/String.h"

namespace scfa::gal
{
  class EffectVariableD3D10 : public EffectVariable
  {
  public:
    /**
     * Keeps the variable name and handles and AddRefs the native effect;
     * throws "invalid effect specified" when there is no effect.
     */
    EffectVariableD3D10(const char* name, ID3D10Effect* dxEffect, ID3D10EffectVariable* variableHandle);

    /**
     * Releases the native effect; the name then goes as a member.
     */
    ~EffectVariableD3D10() override;

    /**
     * Returns the variable name.
     */
    fa::string* GetName() override;

    /**
     * Nothing: D3D10 has no cube render targets to bind. The by-value
     * `shared_ptr` is released on return.
     */
    void SetCubeRenderTarget(std::shared_ptr<CubeRenderTarget> cubeTarget) override;

    /**
     * Binds a render target's shader-resource view to this variable.
     */
    void SetRenderTarget(std::shared_ptr<RenderTarget> renderTarget) override;

    /**
     * Binds a texture's shader-resource view to this variable.
     */
    void SetTexture(std::shared_ptr<Texture> texture) override;

    /**
     * `AsMatrix()->SetMatrix` on this variable.
     */
    void SetMatrix4x4(const Matrix* matrix) override;

    /**
     * Writes `count` floats as raw bytes (`SetRawValue`, `count * 4`).
     */
    void SetFloatArray(std::uint32_t count, const float* values) override;

    /**
     * `AsVector()->SetFloatVector` on this variable.
     */
    void SetVector(const float* vector4) override;

    /**
     * Writes `byteCount` raw bytes (`SetRawValue`).
     */
    void SetValue(const void* data, std::uint32_t byteCount) override;

    /**
     * `AsScalar()->SetFloat` on this variable.
     */
    void SetFloat(float value) override;

    /**
     * `AsScalar()->SetInt` on this variable.
     */
    void SetInt(int value) override;

    /**
     * `AsScalar()->SetBool` on this variable.
     */
    void SetBool(bool value) override;

    /**
     * `AsMatrix()->SetMatrixArray`, falling back to raw bytes when that
     * fails (see the body for the argument it passes).
     */
    void SetMatrixArray(std::uint32_t count, const Matrix* matrices) override;

    /**
     * `AsVector()->SetFloatVectorArray` (see the body for the argument it
     * passes).
     */
    void SetVectorArray(std::uint32_t count, const float* vectors4) override;

    /**
     * Reads the variable's bool annotation `annotationName`.
     */
    bool GetAnnotationBool(bool* outValue, const fa::string& annotationName) override;

    /**
     * Reads the variable's int annotation `annotationName`.
     */
    bool GetAnnotationInt(int* outValue, const fa::string& annotationName) override;

    /**
     * Reads the variable's float annotation `annotationName`.
     */
    bool GetAnnotationFloat(float* outValue, const fa::string& annotationName) override;

    /**
     * Reads the variable's string annotation `annotationName`.
     */
    bool GetAnnotationString(fa::string* outValue, const fa::string& annotationName) override;

  public:
    fa::string name_{};
    ID3D10Effect* dxEffect_ = nullptr;               // held (AddRef) while the wrapper lives
    ID3D10EffectVariable* variableHandle_ = nullptr; // owned by the effect
  };
} // namespace scfa::gal
