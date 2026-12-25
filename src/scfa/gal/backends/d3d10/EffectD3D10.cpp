// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/gal/backends/d3d10/D3D10Private.h"

namespace scfa::gal
{

  /**
   * Starts from an empty context and a null effect, then adopts the caller's
   * through `SetEffect`.
   */
  EffectD3D10::EffectD3D10(
    const EffectContext& context,
    ID3D10Effect* const dxEffect
  )
  {
    SetEffect(context, dxEffect);
  }

  /**
   * Releases the native effect and assigns a fresh context over `context_`.
   */
  void EffectD3D10::Reset()
  {
    SafeRelease(dxEffect_);
    context_ = EffectContext();
  }

  /**
   * Resets, copies `context` into `context_`, adopts `dxEffect`, then empties the copied source buffer, releasing the
   * shared owner first.
   */
  void EffectD3D10::SetEffect(
    const EffectContext& context,
    ID3D10Effect* const dxEffect
  )
  {
    Reset();
    context_ = context;
    dxEffect_ = dxEffect;
    context_.mSourceBuffer.Reset();
  }

  /**
   * `Reset()`; `context_` is then destroyed once, as a member.
   */
  EffectD3D10::~EffectD3D10()
  {
    Reset();
  }

  /**
   * Returns the embedded effect-context lane.
   */
  EffectContext* EffectD3D10::GetContext()
  {
    return &context_;
  }

  /**
   * fa::vector<boost::shared_ptr<scfa::gal::EffectTechnique>> &
   */
  void EffectD3D10::GetTechniques(
    fa::vector<std::shared_ptr<EffectTechnique>>& outTechniques
  )
  {
    if (dxEffect_ == nullptr) {
      ThrowGalError("EffectD3D10.cpp", 52, "effect not valid");
    }

    D3D10_EFFECT_DESC effectDesc{};
    HRESULT result = dxEffect_->GetDesc(&effectDesc);
    if (result < 0) {
      ThrowGalErrorFromHresult("EffectD3D10.cpp", 57, result);
    }

    for (UINT index = 0U; index < effectDesc.Techniques; ++index) {
      ID3D10EffectTechnique* const techniqueHandle = dxEffect_->GetTechniqueByIndex(index);
      if ((techniqueHandle == nullptr) || !techniqueHandle->IsValid()) {
        continue;
      }

      D3D10_TECHNIQUE_DESC techniqueDesc{};
      result = techniqueHandle->GetDesc(&techniqueDesc);
      if (result < 0) {
        ThrowGalErrorFromHresult("EffectD3D10.cpp", 69, result);
      }

      outTechniques.push_back(
        std::shared_ptr<EffectTechnique>(new EffectTechniqueD3D10(techniqueDesc.Name, dxEffect_, techniqueHandle))
      );
    }
  }

  /**
   * Wraps the effect variable called `variableName`; throws when the effect
   * or the variable is missing.
   */
  std::shared_ptr<EffectVariable> EffectD3D10::GetVariable(
    const char* const variableName
  )
  {
    if (dxEffect_ == nullptr) {
      ThrowGalError("EffectD3D10.cpp", 79, "effect not valid");
    }

    ID3D10EffectVariable* const variableHandle = dxEffect_->GetVariableByName(variableName);
    if (variableHandle == nullptr) {
      char message[512] = {};
      std::snprintf(
        message, sizeof(message), "invalid effect variable requested: %s", (variableName != nullptr) ? variableName : ""
      );
      ThrowGalError("EffectD3D10.cpp", 82, message);
    }

    return std::shared_ptr<EffectVariable>(new EffectVariableD3D10(variableName, dxEffect_, variableHandle));
  }

  /**
   * Wraps the technique called `techniqueName`; throws when the effect or
   * the technique is missing.
   */
  std::shared_ptr<EffectTechnique> EffectD3D10::GetTechnique(
    const char* const techniqueName
  )
  {
    if (dxEffect_ == nullptr) {
      ThrowGalError("EffectD3D10.cpp", 89, "effect not valid");
    }

    ID3D10EffectTechnique* const techniqueHandle = dxEffect_->GetTechniqueByName(techniqueName);
    if (techniqueHandle == nullptr) {
      char message[512] = {};
      std::snprintf(
        message,
        sizeof(message),
        "invalid effect technique requested: %s",
        (techniqueName != nullptr) ? techniqueName : ""
      );
      ThrowGalError("EffectD3D10.cpp", 92, message);
    }

    return std::shared_ptr<EffectTechnique>(new EffectTechniqueD3D10(techniqueName, dxEffect_, techniqueHandle));
  }

  /**
   * No-op D3D10 effect reset slot.
   */
  void EffectD3D10::OnReset() {}

  /**
   * No-op D3D10 effect lost-device slot.
   */
  void EffectD3D10::OnLost() {}
} // namespace scfa::gal
