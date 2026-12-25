// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/gal/backends/d3d9/D3D9Private.h"

namespace scfa::gal
{

  /**
   * Starts from an empty context and a null effect, then adopts `context` and
   * `effect` through `SetEffect`.
   */
  EffectD3D9::EffectD3D9(
    const EffectContext& context,
    ID3DXEffect* const effect
  )
  {
    SetEffect(context, effect);
  }

  /**
   * `Reset()`. The context then goes as a member, and the `Effect` base and the
   * weak-this as bases.
   */
  EffectD3D9::~EffectD3D9()
  {
    Reset();
  }

  /**
   * Releases the D3DX effect and assigns an empty context over the current one:
   * a temporary `EffectContext`, `operator=`, and the temporary's destructor.
   */
  void EffectD3D9::Reset()
  {
    SafeRelease(dxEffect_);
    effectContext_ = EffectContext();
  }

  /**
   * Resets, copies `context`, adopts `effect`, then empties the copied source
   * buffer -- the effect keeps the settings but not the bytes.
   */
  void EffectD3D9::SetEffect(
    const EffectContext& context,
    ID3DXEffect* const effect
  )
  {
    Reset();
    effectContext_ = context;
    dxEffect_ = effect;
    effectContext_.mSourceBuffer.Reset();
  }

  /**
   * Returns the embedded effect-context lane.
   */
  EffectContext* EffectD3D9::GetContext()
  {
    return &effectContext_;
  }

  /**
   * Returns the retained D3DX effect interface and throws when missing.
   */
  ID3DXEffect* EffectD3D9::GetDxEffect()
  {
    if (dxEffect_ == nullptr) {
      ThrowGalError("EffectD3D9.cpp", 137, "tried to fetch an effect that is not valid");
    }

    return dxEffect_;
  }

  /**
   * Walks the valid techniques (`FindNextValidTechnique`) and appends a wrapper
   * for each -- `push_back` on the temporary `shared_ptr<EffectTechnique>`.
   */
  void EffectD3D9::GetTechniques(
    fa::vector<std::shared_ptr<EffectTechnique>>& outTechniques
  )
  {
    if (dxEffect_ == nullptr) {
      ThrowGalError("EffectD3D9.cpp", 58, "effect not valid");
    }

    D3DXHANDLE technique = nullptr;
    HRESULT result = dxEffect_->FindNextValidTechnique(nullptr, &technique);
    while (SUCCEEDED(result) && technique != nullptr) {
      D3DXTECHNIQUE_DESC description{};
      result = dxEffect_->GetTechniqueDesc(technique, &description);
      if (FAILED(result)) {
        ThrowGalErrorFromHresult("EffectD3D9.cpp", 66, result);
      }

      outTechniques.push_back(
        std::shared_ptr<EffectTechnique>(new EffectTechniqueD3D9(description.Name, shared_from_this(), technique))
      );
      result = dxEffect_->FindNextValidTechnique(technique, &technique);
    }
  }

  /**
   * Wraps the effect parameter called `variableName`, handing the wrapper `shared_from_this()` as its effect; throws
   * when the effect or the parameter is missing.
   */
  std::shared_ptr<EffectVariable> EffectD3D9::GetVariable(
    const char* const variableName
  )
  {
    if (dxEffect_ == nullptr) {
      ThrowGalError("EffectD3D9.cpp", 76, "effect not valid");
    }

    const D3DXHANDLE parameterHandle = dxEffect_->GetParameterByName(nullptr, variableName);
    if (parameterHandle == nullptr) {
      char message[512] = {};
      std::snprintf(
        message, sizeof(message), "invalid effect variable requested: %s", (variableName != nullptr) ? variableName : ""
      );
      ThrowGalError("EffectD3D9.cpp", 79, message);
    }

    return std::shared_ptr<EffectVariable>(new EffectVariableD3D9(variableName, shared_from_this(), parameterHandle));
  }

  /**
   * Wraps the technique called `techniqueName`, handing the wrapper `shared_from_this()` as its effect; throws when the
   * effect or the technique is missing.
   */
  std::shared_ptr<EffectTechnique> EffectD3D9::GetTechnique(
    const char* const techniqueName
  )
  {
    if (dxEffect_ == nullptr) {
      ThrowGalError("EffectD3D9.cpp", 86, "effect not valid");
    }

    const D3DXHANDLE techniqueHandle = dxEffect_->GetTechniqueByName(techniqueName);
    if (techniqueHandle == nullptr) {
      char message[512] = {};
      std::snprintf(
        message,
        sizeof(message),
        "invalid effect technique requested: %s",
        (techniqueName != nullptr) ? techniqueName : ""
      );
      ThrowGalError("EffectD3D9.cpp", 89, message);
    }

    return std::shared_ptr<EffectTechnique>(
      new EffectTechniqueD3D9(techniqueName, shared_from_this(), techniqueHandle)
    );
  }

  /**
   * Rebinds the effect state manager from current pipeline state and forwards reset notification to D3DX.
   */
  void EffectD3D9::OnReset()
  {
    if (dxEffect_ == nullptr) {
      ThrowGalError("EffectD3D9.cpp", 96, "effect not valid");
    }

    const std::shared_ptr<PipelineState> pipelineState = Device::GetInstance()->GetPipelineState();

    StateManagerD3D9* const stateManager = static_cast<PipelineStateD3D9*>(pipelineState.get())->GetStateManager();
    static_cast<void>(dxEffect_->SetStateManager(stateManager));
    static_cast<void>(dxEffect_->OnResetDevice());
  }

  /**
   * Forwards device-lost notification to the retained D3DX effect.
   */
  void EffectD3D9::OnLost()
  {
    if (dxEffect_ == nullptr) {
      ThrowGalError("EffectD3D9.cpp", 108, "effect not valid");
    }

    static_cast<void>(dxEffect_->OnLostDevice());
  }
} // namespace scfa::gal
