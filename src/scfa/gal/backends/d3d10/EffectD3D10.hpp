// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <d3d10.h>

#include <memory>
#include "scfa/gal/Effect.hpp"
#include "scfa/gal/EffectContext.hpp"
#include "legacy/containers/Vector.h"

namespace scfa::gal
{
  class EffectTechnique;
  class EffectVariable;

  /**
   * Unlike `EffectD3D9` it has no weak-this: its techniques and variables
   * AddRef the native effect instead of referencing the wrapper.
   */
  class EffectD3D10 : public Effect
  {
  public:
    /**
     * `DeviceD3D10::CreateEffect` constructs it.
     */
    EffectD3D10(const EffectContext& context, ID3D10Effect* dxEffect);

    /**
     * `Reset()`; `context_` is then destroyed as a member.
     */
    ~EffectD3D10() override;

    /**
     * Returns the context the effect was built from.
     */
    EffectContext* GetContext() override;

    /**
     * Walks the effect's techniques by index and appends a wrapper for every
     * valid one.
     */
    void GetTechniques(fa::vector<std::shared_ptr<EffectTechnique>>& outTechniques) override;

    /**
     * Wraps the effect variable called `name`; throws when there is none.
     */
    std::shared_ptr<EffectVariable> GetVariable(const char* name) override;

    /**
     * Wraps the technique called `name`; throws when there is none.
     */
    std::shared_ptr<EffectTechnique> GetTechnique(const char* name) override;

    /**
     * Nothing: a D3D10 effect survives a device reset.
     */
    void OnReset() override;

    /**
     * Nothing, for the same reason.
     */
    void OnLost() override;

    /**
     * Releases the native effect and assigns a fresh context over `context_`: a
     * temporary `EffectContext`, `operator=`, and the temporary's destructor.
     */
    void Reset();

    /**
     * Resets, copies `context` into `context_`, adopts `dxEffect`, and empties the
     * copied source buffer -- the effect keeps the settings but not the bytes.
     */
    void SetEffect(const EffectContext& context, ID3D10Effect* dxEffect);

  public:
    EffectContext context_;
    ID3D10Effect* dxEffect_ = nullptr;
  };
} // namespace scfa::gal
