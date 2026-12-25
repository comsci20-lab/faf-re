// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/utils/NonCopyable.h"
#include "legacy/containers/String.h"

namespace scfa::gal
{
  /**
   * One technique of an Effect: begin it, run its passes, end it.
   * Backends: EffectTechniqueD3D9, EffectTechniqueD3D10.
   */
  class EffectTechnique : private scfa::NonCopyable
  {
  public:
    /**
     * Installs the abstract technique vtable.
     */
    EffectTechnique();

    /**
     * Reinstalls the abstract technique vtable; both backend destructors inline
     * it.
     */
    virtual ~EffectTechnique() = 0;

    /**
     * The technique's name in the effect.
     */
    virtual fa::string* GetName() = 0;

    /**
     * Makes this the effect's technique and begins it; returns the number
     * of passes.
     */
    virtual int BeginTechnique() = 0;

    /**
     * Ends the technique `BeginTechnique` began.
     */
    virtual void EndTechnique() = 0;

    /**
     * Begins pass `pass`.
     */
    virtual void BeginPass(int pass) = 0;

    /**
     * Ends the current pass.
     */
    virtual void EndPass() = 0;

    /**
     * Reads the technique's bool annotation `annotationName`; false when
     * it has none.
     */
    virtual bool GetAnnotationBool(bool* outValue, const fa::string& annotationName) = 0;

    /**
     * Reads the technique's int annotation `annotationName`.
     */
    virtual bool GetAnnotationInt(int* outValue, const fa::string& annotationName) = 0;

    /**
     * Reads the technique's float annotation `annotationName`.
     */
    virtual bool GetAnnotationFloat(float* outValue, const fa::string& annotationName) = 0;

    /**
     * Reads the technique's string annotation `annotationName`.
     */
    virtual bool GetAnnotationString(fa::string* outValue, const fa::string& annotationName) = 0;
  };
} // namespace scfa::gal
