// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/math/Vector3.h"

namespace moho
{
  class CameraImpl;
  class CD3DPrimBatcher;
  struct GeomCamera3; // defined as a struct in GeomCamera3.h - the class-key must match or MSVC mangles calls with V
                      // instead of U

  /**
   * The two draw slots, 0 and 2, take
   * `(batcher, gameTick, tickFraction, frameSeconds)`. Both floats travel as
   * floats all the way down: the frame loop (`WRenViewport::Render`) pushes
   * `sCurGameTick`, then `sDeltaFrame` and `sWeightedFrameRate` through the x87
   * stack - never as pointers.
   */
  class IRenderWorldView
  {
  public:
    /**
     * Initializes one world-view render interface base object.
     */
    IRenderWorldView();

    /**
     * Abstract world-view render callback. `tickFraction` is how far the frame is into the current sim tick (the entity
     * interpolant), and `frameSeconds` the weighted frame time.
     */
    virtual void Render(CD3DPrimBatcher* batcher, int gameTick, float tickFraction, float frameSeconds) = 0;

    /**
     * Default no-op for the first optional world-view hook.
     */
    virtual void Func1();

    /**
     * Abstract command-graph render callback, with slot 0's arguments.
     */
    virtual void RenderCommandGraph(CD3DPrimBatcher* batcher, int gameTick, float tickFraction, float frameSeconds) = 0;

    /**
     * Returns active camera object for this world-view lane.
     */
    [[nodiscard]] virtual CameraImpl* GetCamera() = 0;

    /**
     * Returns active camera-view payload for this world-view lane.
     */
    [[nodiscard]] virtual GeomCamera3* GetCameraView() = 0;

    /**
     * Returns camera positional offset used by this world-view lane.
     */
    [[nodiscard]] virtual moho::math::Vector3f* GetCameraOffset() = 0;

    /**
     * Returns camera target zoom for this world-view lane.
     */
    [[nodiscard]] virtual float CameraGetTargetZoom() = 0;

    /**
     * Returns max zoom for this world-view lane.
     */
    [[nodiscard]] virtual float GetMaxZoom() = 0;

    /**
     * Returns current camera zoom for this world-view lane.
     */
    [[nodiscard]] virtual float CameraGetZoom() = 0;

    /**
     * Default optional feature flag lane; returns false.
     */
    [[nodiscard]] virtual bool Func2();

    /**
     * Default minimap indicator lane; returns false.
     */
    [[nodiscard]] virtual bool IsMiniMap();

    /**
     * Updates orthographic/behavior toggle for this view and returns stored state.
     */
    virtual void SetOrthographic(bool enabled) = 0;

    /**
     * Returns whether this view can apply camera shake behavior.
     */
    [[nodiscard]] virtual bool CanShake() = 0;

  protected:
    /**
     * Puts the interface vtable back. The vtable has no destructor slot, so this one is not virtual; nothing deletes
     * through the interface.
     */
    ~IRenderWorldView() {}
  };
} // namespace moho
