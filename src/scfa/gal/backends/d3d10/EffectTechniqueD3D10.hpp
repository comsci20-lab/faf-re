// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <d3d10.h>

#include "scfa/gal/EffectTechnique.hpp"
#include "legacy/containers/String.h"

namespace scfa::gal
{
  class EffectTechniqueD3D10 : public EffectTechnique
  {
  public:
    /**
     * Keeps the technique name and handles and AddRefs the native effect;
     * throws "invalid effect specified" when there is no effect.
     */
    EffectTechniqueD3D10(const char* name, ID3D10Effect* dxEffect, ID3D10EffectTechnique* techniqueHandle);

    /**
     * Releases the native effect; the name then goes as a member.
     */
    ~EffectTechniqueD3D10() override;

    /**
     * Returns the technique name.
     */
    fa::string* GetName() override;

    /**
     * Begins this technique on the active device and returns its pass count.
     */
    int BeginTechnique() override;

    /**
     * Ends the technique and clears the begin/end tracking.
     */
    void EndTechnique() override;

    /**
     * Applies pass `pass` of the technique.
     */
    void BeginPass(int pass) override;

    /**
     * Checks the begin/end sequencing; D3D10 has nothing to end per pass.
     */
    void EndPass() override;

    /**
     * Reads the technique's bool annotation `annotationName`.
     */
    bool GetAnnotationBool(bool* outValue, const fa::string& annotationName) override;

    /**
     * Reads the technique's int annotation `annotationName`.
     */
    bool GetAnnotationInt(int* outValue, const fa::string& annotationName) override;

    /**
     * Reads the technique's float annotation `annotationName`.
     */
    bool GetAnnotationFloat(float* outValue, const fa::string& annotationName) override;

    /**
     * Reads the technique's string annotation `annotationName`.
     */
    bool GetAnnotationString(fa::string* outValue, const fa::string& annotationName) override;

  public:
    fa::string name_{};
    ID3D10Effect* dxEffect_ = nullptr;                 // held (AddRef) while the wrapper lives
    ID3D10EffectTechnique* techniqueHandle_ = nullptr; // owned by the effect
    bool beginEndActive_ = false;
  };
} // namespace scfa::gal
