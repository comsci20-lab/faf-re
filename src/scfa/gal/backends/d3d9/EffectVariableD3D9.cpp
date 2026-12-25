// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/gal/backends/d3d9/D3D9Private.h"

namespace scfa::gal
{
  namespace
  {

    /**
     * The same lock-and-check for the `EffectVariableD3D9` entry points.
     */
    std::shared_ptr<EffectD3D9> LockEffectVariableOrThrow(
      const std::weak_ptr<EffectD3D9>& weakEffect,
      const int line
    )
    {
      std::shared_ptr<EffectD3D9> effect = weakEffect.lock();
      if (!effect) {
        ThrowGalError("EffectVariableD3D9.cpp", line, "tried to use an effect that is not valid");
      }

      return effect;
    }
  } // namespace

  /**
   * Keeps `name`, a weak reference to `effect` and the parameter handle; throws "invalid effect specified"
   * (EffectVariableD3D9.cpp:37) when the effect has already expired.
   */
  EffectVariableD3D9::EffectVariableD3D9(
    const char* const name,
    const std::shared_ptr<EffectD3D9> effect,
    const D3DXHANDLE handle
  )
    : name_(name)
    , effect_(effect)
    , handle_(handle)
  {
    if (effect_.expired()) {
      ThrowGalError("EffectVariableD3D9.cpp", 37, "effect given is not valid");
    }
  }

  /**
   * Nothing of its own: the weak effect reference and the name go as
   * members, then the `EffectVariable` base.
   */
  EffectVariableD3D9::~EffectVariableD3D9() = default;

  /**
   * Returns the parameter name.
   */
  fa::string* EffectVariableD3D9::GetName()
  {
    return &name_;
  }

  /**
   * Writes one boolean parameter into the backing D3DX effect variable handle.
   */
  void EffectVariableD3D9::SetBool(
    const bool value
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectVariableOrThrow(effect_, 52);
    const HRESULT result = effect->GetDxEffect()->SetBool(handle_, value ? TRUE : FALSE);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectVariableD3D9.cpp", 57, result);
    }
  }

  /**
   * Writes one integer parameter into the backing D3DX effect variable handle.
   */
  void EffectVariableD3D9::SetInt(
    const int value
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectVariableOrThrow(effect_, 63);
    const HRESULT result = effect->GetDxEffect()->SetInt(handle_, value);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectVariableD3D9.cpp", 68, result);
    }
  }

  /**
   * Writes a single vector4 payload into the backing D3DX effect variable handle.
   */
  void EffectVariableD3D9::SetVector(
    const float* const vector4
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectVariableOrThrow(effect_, 85);
    const HRESULT result = effect->GetDxEffect()->SetVector(handle_, reinterpret_cast<const D3DXVECTOR4*>(vector4));
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectVariableD3D9.cpp", 90, result);
    }
  }

  /**
   * `ID3DXEffect::SetVectorArray` on this parameter, with the address of the `vectors4` parameter itself as the data
   * (where slots 6, 7 and 12 load their pointer).
   */
  void EffectVariableD3D9::SetVectorArray(
    const std::uint32_t count,
    const float* const vectors4
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectVariableOrThrow(effect_, 96);
    const HRESULT result =
      effect->GetDxEffect()->SetVectorArray(handle_, reinterpret_cast<const D3DXVECTOR4*>(&vectors4), count);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectVariableD3D9.cpp", 101, result);
    }
  }

  /**
   * Writes one float parameter into the backing D3DX effect variable handle.
   */
  void EffectVariableD3D9::SetFloat(
    const float value
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectVariableOrThrow(effect_, 74);
    const HRESULT result = effect->GetDxEffect()->SetFloat(handle_, value);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectVariableD3D9.cpp", 79, result);
    }
  }

  /**
   * Writes a float-array payload into the backing D3DX effect variable handle.
   */
  void EffectVariableD3D9::SetFloatArray(
    const std::uint32_t count,
    const float* const values
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectVariableOrThrow(effect_, 107);
    const HRESULT result = effect->GetDxEffect()->SetFloatArray(handle_, values, count);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectVariableD3D9.cpp", 112, result);
    }
  }

  /**
   * Writes an untyped byte payload into the backing D3DX effect variable handle.
   */
  void EffectVariableD3D9::SetValue(
    const void* const data,
    const std::uint32_t byteCount
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectVariableOrThrow(effect_, 118);
    const HRESULT result = effect->GetDxEffect()->SetValue(handle_, data, byteCount);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectVariableD3D9.cpp", 123, result);
    }
  }

  /**
   * Writes a 4x4 matrix payload into the backing D3DX effect variable handle.
   */
  void EffectVariableD3D9::SetMatrix4x4(
    const Matrix* const matrix
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectVariableOrThrow(effect_, 129);
    const HRESULT result = effect->GetDxEffect()->SetMatrix(handle_, reinterpret_cast<const D3DXMATRIX*>(matrix));
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectVariableD3D9.cpp", 134, result);
    }
  }

  /**
   * Writes a matrix-array payload into the backing D3DX effect variable handle.
   */
  void EffectVariableD3D9::SetMatrixArray(
    const std::uint32_t count,
    const Matrix* const matrices
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectVariableOrThrow(effect_, 140);
    const HRESULT result =
      effect->GetDxEffect()->SetMatrixArray(handle_, reinterpret_cast<const D3DXMATRIX*>(matrices), count);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectVariableD3D9.cpp", 145, result);
    }
  }

  /**
   * Binds a texture wrapper lane (2D/volume/cube) to the backing D3DX effect parameter.
   */
  void EffectVariableD3D9::SetTexture(
    const std::shared_ptr<Texture> texture
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectVariableOrThrow(effect_, 151);
    IDirect3DBaseTexture9* textureHandle = nullptr;

    if (texture) {
      auto* const textureD3D9 = static_cast<TextureD3D9*>(texture.get());
      textureHandle = textureD3D9->GetTexture1();
      if (textureHandle == nullptr) {
        textureHandle = textureD3D9->GetTexture2();
      }
      if (textureHandle == nullptr) {
        textureHandle = textureD3D9->GetTexture3();
      }
    }

    const HRESULT result = effect->GetDxEffect()->SetTexture(handle_, textureHandle);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectVariableD3D9.cpp", 183, result);
    }
  }

  /**
   * Binds a colour render target's texture (`RenderTargetD3D9::GetTexture`,
   * not its surface) to this effect parameter; a null target unbinds it.
   */
  void EffectVariableD3D9::SetRenderTarget(
    const std::shared_ptr<RenderTarget> renderTarget
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectVariableOrThrow(effect_, 189);
    IDirect3DTexture9* const textureHandle =
      (renderTarget.get() != nullptr) ? static_cast<RenderTargetD3D9*>(renderTarget.get())->GetTexture() : nullptr;

    const HRESULT result = effect->GetDxEffect()->SetTexture(handle_, textureHandle);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectVariableD3D9.cpp", 201, result);
    }
  }

  /**
   * Binds a cube render target's texture (`CubeRenderTargetD3D9::GetTexture`)
   * to this effect parameter; a null target unbinds it.
   */
  void EffectVariableD3D9::SetCubeRenderTarget(
    const std::shared_ptr<CubeRenderTarget> cubeTarget
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectVariableOrThrow(effect_, 207);
    IDirect3DCubeTexture9* const textureHandle =
      (cubeTarget.get() != nullptr) ? static_cast<CubeRenderTargetD3D9*>(cubeTarget.get())->GetTexture() : nullptr;

    const HRESULT result = effect->GetDxEffect()->SetTexture(handle_, textureHandle);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectVariableD3D9.cpp", 219, result);
    }
  }

  /**
   * Retrieves a boolean annotation from this parameter handle by name.
   */
  bool EffectVariableD3D9::GetAnnotationBool(
    bool* const outValue,
    const fa::string& annotationName
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectVariableOrThrow(effect_, 225);
    ID3DXEffect* const dxEffect = effect->GetDxEffect();
    const D3DXHANDLE annotationHandle = dxEffect->GetAnnotationByName(handle_, annotationName.c_str());
    if (annotationHandle == nullptr) {
      return false;
    }

    int rawValue = 0;
    const HRESULT result = dxEffect->GetBool(annotationHandle, &rawValue);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectVariableD3D9.cpp", 235, result);
    }

    *outValue = (rawValue == 1);
    return true;
  }

  /**
   * Retrieves an integer annotation from this parameter handle by name.
   */
  bool EffectVariableD3D9::GetAnnotationInt(
    int* const outValue,
    const fa::string& annotationName
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectVariableOrThrow(effect_, 245);
    ID3DXEffect* const dxEffect = effect->GetDxEffect();
    const D3DXHANDLE annotationHandle = dxEffect->GetAnnotationByName(handle_, annotationName.c_str());
    if (annotationHandle == nullptr) {
      return false;
    }

    const HRESULT result = dxEffect->GetInt(annotationHandle, outValue);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectVariableD3D9.cpp", 254, result);
    }

    return true;
  }

  /**
   * Retrieves a float annotation from this parameter handle by name.
   */
  bool EffectVariableD3D9::GetAnnotationFloat(
    float* const outValue,
    const fa::string& annotationName
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectVariableOrThrow(effect_, 262);
    ID3DXEffect* const dxEffect = effect->GetDxEffect();
    const D3DXHANDLE annotationHandle = dxEffect->GetAnnotationByName(handle_, annotationName.c_str());
    if (annotationHandle == nullptr) {
      return false;
    }

    const HRESULT result = dxEffect->GetFloat(annotationHandle, outValue);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectVariableD3D9.cpp", 271, result);
    }

    return true;
  }

  /**
   * Retrieves a string annotation from this parameter handle by name.
   */
  bool EffectVariableD3D9::GetAnnotationString(
    fa::string* const outValue,
    const fa::string& annotationName
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectVariableOrThrow(effect_, 279);
    ID3DXEffect* const dxEffect = effect->GetDxEffect();
    const D3DXHANDLE annotationHandle = dxEffect->GetAnnotationByName(handle_, annotationName.c_str());
    if (annotationHandle == nullptr) {
      return false;
    }

    const char* annotationText = nullptr;
    const HRESULT result = dxEffect->GetString(annotationHandle, &annotationText);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectVariableD3D9.cpp", 289, result);
    }

    outValue->assign_owned(annotationText != nullptr ? annotationText : "");
    return true;
  }
} // namespace scfa::gal
