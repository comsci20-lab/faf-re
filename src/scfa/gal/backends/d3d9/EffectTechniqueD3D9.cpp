// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/gal/backends/d3d9/D3D9Private.h"

namespace scfa::gal
{
  namespace
  {

    /**
     * The active backend device whenever any D3D9 body in this file runs. These bodies reach `Device::GetInstance()`,
     * which is typed as the abstract base.
     */
    [[nodiscard]] DeviceD3D9& ActiveDeviceD3D9()
    {
      return *static_cast<DeviceD3D9*>(Device::GetInstance());
    }

    std::shared_ptr<EffectD3D9> LockEffectOrThrow(
      const std::weak_ptr<EffectD3D9>& weakEffect,
      const int line
    )
    {
      std::shared_ptr<EffectD3D9> effect = weakEffect.lock();
      if (!effect) {
        ThrowGalError("EffectTechniqueD3D9.cpp", line, "tried to use an effect that is not valid");
      }

      return effect;
    }
  } // namespace

  /**
   * Keeps `name`, a weak reference to `effect` and the technique handle; throws "invalid effect specified"
   * (EffectTechniqueD3D9.cpp:36) when the effect has already expired.
   */
  EffectTechniqueD3D9::EffectTechniqueD3D9(
    const char* const name,
    const std::shared_ptr<EffectD3D9> effect,
    const D3DXHANDLE handle
  )
    : name_(name)
    , effect_(effect)
    , handle_(handle)
  {
    if (effect_.expired()) {
      ThrowGalError("EffectTechniqueD3D9.cpp", 36, "effect given is not valid");
    }
  }

  /**
   * Nothing of its own. The weak effect reference and the name go as members, then the `EffectTechnique` base; the
   * handle and the begin/end flag are left as they are.
   */
  EffectTechniqueD3D9::~EffectTechniqueD3D9() = default;

  /**
   * Returns the local technique-name string lane.
   */
  fa::string* EffectTechniqueD3D9::GetName()
  {
    return &name_;
  }

  /**
   * Validates begin/end state, binds this technique on the effect, then begins the technique pass chain.
   */
  int EffectTechniqueD3D9::BeginTechnique()
  {
    if (beginEndActive_) {
      ThrowGalError("EffectTechniqueD3D9.cpp", 50, "effect technique begin and end do not match");
    }

    std::shared_ptr<EffectD3D9> effect = LockEffectOrThrow(effect_, 53);
    ID3DXEffect* const dxEffect = effect->GetDxEffect();
    const HRESULT setTechniqueResult = dxEffect->SetTechnique(handle_);
    if (setTechniqueResult < 0) {
      ThrowGalErrorFromHresult("EffectTechniqueD3D9.cpp", 58, setTechniqueResult);
    }

    ActiveDeviceD3D9().BeginTechnique();

    unsigned int passCount = 0U;
    const HRESULT beginResult = dxEffect->Begin(&passCount, 1U);
    if (beginResult < 0) {
      ThrowGalErrorFromHresult("EffectTechniqueD3D9.cpp", 67, beginResult);
    }

    beginEndActive_ = true;
    return static_cast<int>(passCount);
  }

  /**
   * Validates begin/end state, ends the active technique, and clears local begin/end tracking.
   */
  void EffectTechniqueD3D9::EndTechnique()
  {
    if (!beginEndActive_) {
      ThrowGalError("EffectTechniqueD3D9.cpp", 76, "effect technique begin and end do not match");
    }

    std::shared_ptr<EffectD3D9> effect = LockEffectOrThrow(effect_, 79);
    const HRESULT result = effect->GetDxEffect()->End();
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectTechniqueD3D9.cpp", 84, result);
    }

    ActiveDeviceD3D9().EndTechnique();
    beginEndActive_ = false;
  }

  /**
   * Begins the selected pass on the active technique.
   */
  void EffectTechniqueD3D9::BeginPass(
    const int pass
  )
  {
    if (!beginEndActive_) {
      ThrowGalError("EffectTechniqueD3D9.cpp", 94, "effect technique begin and end do not match");
    }

    std::shared_ptr<EffectD3D9> effect = LockEffectOrThrow(effect_, 97);
    const HRESULT result = effect->GetDxEffect()->BeginPass(static_cast<unsigned int>(pass));
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectTechniqueD3D9.cpp", 102, result);
    }
    RecordStateChange(); // FAF instrumentation (scfa/gal/DrawStatistics.h).
  }

  /**
   * Ends the currently active pass on the technique.
   */
  void EffectTechniqueD3D9::EndPass()
  {
    if (!beginEndActive_) {
      ThrowGalError("EffectTechniqueD3D9.cpp", 107, "effect technique begin and end do not match");
    }

    std::shared_ptr<EffectD3D9> effect = LockEffectOrThrow(effect_, 110);
    const HRESULT result = effect->GetDxEffect()->EndPass();
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectTechniqueD3D9.cpp", 115, result);
    }
  }

  /**
   * Commits the effect parameters changed inside the active pass. D3DX only applies parameters at `BeginPass`, so a
   * caller that sets new values between draws of one pass has to commit them before each draw.
   */
  void EffectTechniqueD3D9::CommitChanges()
  {
    if (!beginEndActive_) {
      ThrowGalError("EffectTechniqueD3D9.cpp", 0, "effect technique begin and end do not match");
    }

    std::shared_ptr<EffectD3D9> effect = LockEffectOrThrow(effect_, 0);
    const HRESULT result = effect->GetDxEffect()->CommitChanges();
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectTechniqueD3D9.cpp", 0, result);
    }
  }

  /**
   * Looks up and reads a bool annotation from the active technique.
   */
  bool EffectTechniqueD3D9::GetAnnotationBool(
    bool* const outValue,
    const fa::string& annotationName
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectOrThrow(effect_, 121);
    ID3DXEffect* const dxEffect = effect->GetDxEffect();
    const D3DXHANDLE annotationHandle = dxEffect->GetAnnotationByName(handle_, annotationName.c_str());
    if (annotationHandle == nullptr) {
      return false;
    }

    int rawValue = 0;
    const HRESULT result = dxEffect->GetBool(annotationHandle, &rawValue);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectTechniqueD3D9.cpp", 131, result);
    }

    *outValue = (rawValue == 1);
    return true;
  }

  /**
   * Looks up and reads an integer annotation from the active technique.
   */
  bool EffectTechniqueD3D9::GetAnnotationInt(
    int* const outValue,
    const fa::string& annotationName
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectOrThrow(effect_, 141);
    ID3DXEffect* const dxEffect = effect->GetDxEffect();
    const D3DXHANDLE annotationHandle = dxEffect->GetAnnotationByName(handle_, annotationName.c_str());
    if (annotationHandle == nullptr) {
      return false;
    }

    const HRESULT result = dxEffect->GetInt(annotationHandle, outValue);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectTechniqueD3D9.cpp", 150, result);
    }

    return true;
  }

  /**
   * Looks up and reads a float annotation from the active technique.
   */
  bool EffectTechniqueD3D9::GetAnnotationFloat(
    float* const outValue,
    const fa::string& annotationName
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectOrThrow(effect_, 158);
    ID3DXEffect* const dxEffect = effect->GetDxEffect();
    const D3DXHANDLE annotationHandle = dxEffect->GetAnnotationByName(handle_, annotationName.c_str());
    if (annotationHandle == nullptr) {
      return false;
    }

    const HRESULT result = dxEffect->GetFloat(annotationHandle, outValue);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectTechniqueD3D9.cpp", 167, result);
    }

    return true;
  }

  /**
   * Looks up and reads a string annotation from the active technique.
   */
  bool EffectTechniqueD3D9::GetAnnotationString(
    fa::string* const outValue,
    const fa::string& annotationName
  )
  {
    std::shared_ptr<EffectD3D9> effect = LockEffectOrThrow(effect_, 175);
    ID3DXEffect* const dxEffect = effect->GetDxEffect();
    const D3DXHANDLE annotationHandle = dxEffect->GetAnnotationByName(handle_, annotationName.c_str());
    if (annotationHandle == nullptr) {
      return false;
    }

    const char* annotationText = nullptr;
    const HRESULT result = dxEffect->GetString(annotationHandle, &annotationText);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectTechniqueD3D9.cpp", 185, result);
    }

    outValue->assign_owned(annotationText != nullptr ? annotationText : "");
    return true;
  }
} // namespace scfa::gal
