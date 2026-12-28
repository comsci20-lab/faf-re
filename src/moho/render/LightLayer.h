// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation (`ren_LightLayer`): the light that ray-traced ambient light (ren_RayAo), the lamps
// (ren_DynamicLights) and bounce light (ren_RayBounce) add to a view, kept in one buffer of points and put on the frame
// by one full-size pass instead of one each. The points are those of ren_RayPoints: about as many at 3840x2160 as at
// 1920x1080, each with the surface it lies on (LightLayerShader.h).
//
// The three effects are drawn by three calls of the view, in that order. The last one that runs draws the layer
// (LightLayerPlan.h); the earlier ones write their points and leave the frame alone. An effect without another beside
// it draws itself as it does with the switch off, and so does ambient light that isn't traced.

#include <cstdint>

#include <memory>

#include "moho/render/LightLayerPlan.h"
#include "moho/render/RayPoints.h"

namespace scfa::gal
{
  class Device;
  class GpuBuffer;
  class GpuProgram;
  class RenderTarget;
} // namespace scfa::gal

namespace moho
{
  struct GeomCamera3;

  extern int ren_LightLayer;
  extern int ren_LightCopySkip;
  extern int ren_LightLayerQuads;

  class LightLayer
  {
  public:
    [[nodiscard]] static LightLayer& Get();

    /** `ren_LightLayer` is on, the device traces rays and the layer's programs built. */
    [[nodiscard]] bool Wanted();

    /**
     * Traced ambient light of the view at (`x`, `y`): the points to write when a later call draws them, on Grid().
     * Null when nothing joins it: it draws itself.
     */
    [[nodiscard]] scfa::gal::GpuBuffer* TakeAmbient(const GeomCamera3& camera, int x, int y, int width, int height);

    /** Asked where the view decides on the lamps: they wait for the bounce call, which draws them. */
    [[nodiscard]] bool LampsWait();

    /**
     * Asked before the bounce call: it needs a copy of the frame. False when it can read the bound target itself, as
     * no lamp's light is put over the frame by it (ren_LightCopySkip).
     */
    [[nodiscard]] bool NeedsFrameCopy(const GeomCamera3& camera, int width, int height);

    /** The bounce call came. True when it has light of the earlier calls to draw. */
    [[nodiscard]] bool BounceCame();

    /** Ambient light is in the layer and not on the frame yet. */
    [[nodiscard]] bool HoldsAmbient() const noexcept
    {
      return mPass.HoldsAmbient();
    }

    /** The view's points for the lamps, their surfaces written first when ambient light didn't; null without memory. */
    [[nodiscard]] scfa::gal::GpuBuffer* TakeLamps(const GeomCamera3& camera, int x, int y, int width, int height);

    /** The view's three calls are over: draws light that waited for a call that didn't come. */
    void EndView(const GeomCamera3& camera, int x, int y, int width, int height);

    /** Nothing of the view is left to draw. */
    void Release() noexcept
    {
      mPass.Finish();
    }

    /** The points of the view the layer holds. */
    [[nodiscard]] scfa::gal::GpuBuffer* Points() const noexcept
    {
      return mPoints;
    }

    [[nodiscard]] const RayPointGrid& Grid() const noexcept
    {
      return mGrid;
    }

    /**
     * Puts the layer on the bound colour target. `frame`, a copy of it, is needed only with lamps in the layer; without
     * one their light is left out.
     */
    void Draw(const GeomCamera3& camera, int x, int y, int width, int height, scfa::gal::RenderTarget* frame);

  private:
    /** The bounce call comes after this one, as far as the layer can know. */
    [[nodiscard]] bool BounceFollows();

    /** The view's grid and a buffer for its points. */
    [[nodiscard]] bool Start(const GeomCamera3& camera, int x, int y, int width, int height);

    scfa::gal::Device* mDevice = nullptr;
    bool mSupported = false;
    std::shared_ptr<scfa::gal::GpuProgram> mSurface;
    std::shared_ptr<scfa::gal::GpuProgram> mFactor;
    std::shared_ptr<scfa::gal::GpuProgram> mOver;
    std::shared_ptr<scfa::gal::GpuProgram> mFactorInQuads; // ren_LightLayerQuads: the two with the points read once
    std::shared_ptr<scfa::gal::GpuProgram> mOverInQuads;
    LightLayerPass mPass;
    RayPointGrid mGrid;
    RayPointBuffer mBuffer;
    scfa::gal::GpuBuffer* mPoints = nullptr;
    RayPointLog mLog;
    std::uint32_t mFrame = 0U;
  };
} // namespace moho
