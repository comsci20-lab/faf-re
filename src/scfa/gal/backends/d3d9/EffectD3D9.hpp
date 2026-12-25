// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include <d3dx9effect.h>

#include <memory>
#include <memory>
#include "scfa/gal/Effect.hpp"
#include "scfa/gal/EffectContext.hpp"
#include "legacy/containers/Vector.h"

namespace scfa::gal
{
  class EffectTechnique;
  class EffectVariable;

  /**
   * `enable_shared_from_this` is the first declared base: both constructors
   * build its weak-this before the `Effect` subobject, and MSVC still
   * places the polymorphic `Effect`. The techniques and variables it
   * hands out hold it weakly through `shared_from_this()` and lock it on every
   * call.
   */
  class EffectD3D9 : public std::enable_shared_from_this<EffectD3D9>, public Effect
  {
  public:
    /**
     * Starts from an empty context and a null effect, then adopts `context` and `effect` through `SetEffect`.
     * `DeviceD3D9`'s two effect builders construct it.
     */
    EffectD3D9(const EffectContext& context, ID3DXEffect* effect);

    /**
     * `Reset()`; the context, the `Effect` base and the weak-this then go
     * as a member and bases.
     */
    ~EffectD3D9() override;

    /**
     * Returns the context the effect was built from.
     */
    EffectContext* GetContext() override;

    /**
     * Walks the D3DX effect's valid techniques and appends a wrapper for
     * each to `outTechniques`.
     */
    void GetTechniques(fa::vector<std::shared_ptr<EffectTechnique>>& outTechniques) override;

    /**
     * Wraps the effect parameter called `name`; throws when there is none.
     */
    std::shared_ptr<EffectVariable> GetVariable(const char* name) override;

    /**
     * Wraps the technique called `name`; throws when there is none.
     */
    std::shared_ptr<EffectTechnique> GetTechnique(const char* name) override;

    /**
     * Points the effect at the pipeline state's state manager again and
     * forwards the reset to D3DX.
     */
    void OnReset() override;

    /**
     * Forwards the device loss to D3DX.
     */
    void OnLost() override;

    /**
     * Returns the D3DX effect; throws when there is none.
     */
    ID3DXEffect* GetDxEffect();

    /**
     * Releases the D3DX effect and assigns an empty context over the
     * current one.
     */
    void Reset();

    /**
     * Resets, copies `context`, adopts `effect`, then empties the copied
     * source buffer: the effect keeps the settings but not the bytes.
     */
    void SetEffect(const EffectContext& context, ID3DXEffect* effect);

  public:
    EffectContext effectContext_;
    ID3DXEffect* dxEffect_ = nullptr;
  };
} // namespace scfa::gal
