// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "scfa/core/utils/NonCopyable.h"
#include <memory>
#include "scfa/gal/Matrix.h"
#include "legacy/containers/String.h"

namespace scfa::gal
{
  class CubeRenderTarget;
  class DepthStencilTarget;
  class RenderTarget;
  class Texture;

  /**
   * One variable (effect parameter) of an Effect. Backends: EffectVariableD3D9,
   * EffectVariableD3D10.
   */
  class EffectVariable : private scfa::NonCopyable
  {
  public:
    /**
     * Installs the abstract variable vtable.
     */
    EffectVariable();

    /**
     * Reinstalls the abstract variable vtable; both backend destructors inline
     * it.
     */
    virtual ~EffectVariable() = 0;

    /**
     * The variable's name in the effect.
     */
    virtual fa::string* GetName() = 0;

    /**
     * Binds a cube render target's texture; a null target unbinds.
     */
    virtual void SetCubeRenderTarget(std::shared_ptr<CubeRenderTarget> cubeTarget) = 0;

    /**
     * Binds a colour render target's texture; a null target unbinds.
     */
    virtual void SetRenderTarget(std::shared_ptr<RenderTarget> renderTarget) = 0;

    /**
     * Binds a texture; a null texture unbinds.
     */
    virtual void SetTexture(std::shared_ptr<Texture> texture) = 0;

    /**
     * Sets a 4x4 matrix.
     */
    virtual void SetMatrix4x4(const Matrix* matrix) = 0;

    /**
     * Sets `count` floats.
     */
    virtual void SetFloatArray(std::uint32_t count, const float* values) = 0;

    /**
     * Sets a four-float vector.
     */
    virtual void SetVector(const float* vector4) = 0;

    /**
     * Sets the variable's raw bytes.
     */
    virtual void SetValue(const void* data, std::uint32_t byteCount) = 0;

    virtual void SetFloat(float value) = 0;

    virtual void SetInt(int value) = 0;

    virtual void SetBool(bool value) = 0;

    /**
     * Sets `count` 4x4 matrices.
     */
    virtual void SetMatrixArray(std::uint32_t count, const Matrix* matrices) = 0;

    /**
     * Sets `count` four-float vectors.
     */
    virtual void SetVectorArray(std::uint32_t count, const float* vectors4) = 0;

    /**
     * Reads the variable's bool annotation `annotationName`; false when it
     * has none.
     */
    virtual bool GetAnnotationBool(bool* outValue, const fa::string& annotationName) = 0;

    virtual bool GetAnnotationInt(int* outValue, const fa::string& annotationName) = 0;

    virtual bool GetAnnotationFloat(float* outValue, const fa::string& annotationName) = 0;

    virtual bool GetAnnotationString(fa::string* outValue, const fa::string& annotationName) = 0;

    /**
     * Binds a depth/stencil target's depth as a texture (the target has to have been created sampled); a null target
     * unbinds.
     */
    virtual void SetDepthStencil(
      std::shared_ptr<DepthStencilTarget> depthStencil
    )
    {
      static_cast<void>(depthStencil);
    }
  };
} // namespace scfa::gal
