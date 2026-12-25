// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <d3d9.h>

#include "scfa/gal/Matrix.h"
#include "scfa/gal/PipelineState.hpp"

namespace scfa::gal
{
  class StateManagerD3D9;

  class PipelineStateD3D9 : public PipelineState
  {
  public:
    /**
     * Initializes pipeline-state defaults and constructs one retained D3D9
     * state-manager instance for the supplied native device.
     */
    explicit PipelineStateD3D9(IDirect3DDevice9* nativeDevice);

    /**
     * Releases the effect state manager.
     */
    ~PipelineStateD3D9() override;

    /**
     * Returns the retained D3D9 effect state-manager interface pointer.
     */
    StateManagerD3D9* GetStateManager();

    /**
     * Applies fog enable/disable state and projection-fog payload lanes on the
     * retained state manager.
     */
    void SetFogState(bool enable, const Matrix* projection, float fogStart, float fogEnd, int fogColor);

    int SetWireframeState(bool enabled);

    /**
     * Rebuilds and applies retained color-write mask from two toggle lanes.
     */
    int SetColorWriteState(bool arg1, bool arg2);

    /**
     * Reapplies retained technique begin-state render-state defaults.
     */
    void BeginTechnique();

    void EndTechnique();

    /**
     * Clears all 16 texture stages through the retained D3D9 state manager.
     */
    int ClearTextures();

    /**
     * Reapplies the baseline D3D9 render/sampler/texture-stage state matrix.
     */
    int InitState();

  public:
    StateManagerD3D9* stateManager_ = nullptr; // an AddRef-counted ID3DXEffectStateManager
    std::uint32_t colorWriteEnable_ = 0x0F;
  };
} // namespace scfa::gal
