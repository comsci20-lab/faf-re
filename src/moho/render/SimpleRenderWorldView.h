// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/render/IRenderWorldView.h"

namespace moho
{
  class SimpleRenderWorldView final : public IRenderWorldView
  {
  public:
    /**
     * Binds the view to one camera payload, shake off. `RenderPreviewImage`
     * builds its strategic-map preview view with this.
     */
    explicit SimpleRenderWorldView(GeomCamera3* cameraView);

    /**
     * Default world-view render callback; intentionally no-op.
     */
    void Render(CD3DPrimBatcher* batcher, int gameTick, float tickFraction, float frameSeconds) override;

    /**
     * Default command-graph render callback; intentionally no-op.
     */
    void RenderCommandGraph(CD3DPrimBatcher* batcher, int gameTick, float tickFraction, float frameSeconds) override;

    /**
     * Returns null camera handle for the simple world-view lane.
     */
    [[nodiscard]] CameraImpl* GetCamera() override;

    /**
     * Returns stored camera-view payload pointer.
     */
    [[nodiscard]] GeomCamera3* GetCameraView() override;

    /**
     * Returns process-wide zero camera-offset vector.
     */
    [[nodiscard]] moho::math::Vector3f* GetCameraOffset() override;

    /**
     * Returns default target zoom (0.0f).
     */
    [[nodiscard]] float CameraGetTargetZoom() override;

    /**
     * Returns default max zoom (0.0f).
     */
    [[nodiscard]] float GetMaxZoom() override;

    /**
     * Returns default current zoom (0.0f).
     */
    [[nodiscard]] float CameraGetZoom() override;

    /**
     * Stores toggle byte and returns written state.
     */
    void SetOrthographic(bool enabled) override;

    /**
     * Returns the stored toggle byte.
     */
    [[nodiscard]] bool CanShake() override;

  public:
    bool mCanShake;
    GeomCamera3* mCameraView;
  };
} // namespace moho
