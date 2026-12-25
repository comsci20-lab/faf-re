// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <chrono>
#include <cstdint>
#include <string>

#include <memory>

#include "moho/render/RayPoints.h"

namespace scfa::gal
{
  class Device;
  class GpuBuffer;
  class GpuProgram;
} // namespace scfa::gal

namespace moho
{
  struct GeomCamera3;
  class Shadow;

  extern int ren_Ao;
  extern int ren_RayAo;

  /**
   * Added in our engine implementation (`ren_AmbientOcclusion`, `ren_Ao`): ambient occlusion, the darkening in
   * creases, under units and where terrain meets them, from the depth of terrain and the opaque meshes, in one frame
   * slot (after the opaque meshes, before effects and water). At most one occlusion kernel runs at a time:
   *  - Standard: this renderer's compute kernel, with contact shadows and terrain shadows (Direct3D 12 and Vulkan; it
   * reads the bound depth target, `GpuBindings::readBoundDepth`);
   *  - Low, Medium, High: GTAO (AmbientOcclusion.h, scfa::gal::AmbientOcclusionPass; Direct3D 11 too), after which the
   * compute pass only adds the contact and terrain shadows;
   *  - with a ray-traced scene this frame, the traced occlusion (`ren_RayAo`) in the compute pass.
   * Direct3D 9 keeps the original look.
   */
  class AmbientOcclusionRenderer
  {
  public:
    [[nodiscard]] static AmbientOcclusionRenderer& Get();

    /** The option is not Off and the device has an occlusion kernel (the compute one, or GTAO's GPU programs). */
    [[nodiscard]] bool IsActive();

    /**
     * Darkens the bound colour target over the view at (`x`, `y`), `width` by `height` pixels, by the occlusion the
     * bound depth shows.
     */
    void
    Render(const GeomCamera3& camera, int x, int y, int width, int height, float shadowReach, const Shadow* shadow);

  private:
    /** Re-bakes terrain shadows when the map's heightfield or the sun changed; false when there are none. */
    [[nodiscard]] bool PrepareTerrainShadows(const float sun[3]);

    /** The programs that trace on a coarser grid (ren_RayPoints), made when a view first needs them. */
    [[nodiscard]] bool PreparePointPrograms();

    /** The program that traces into the light layer (ren_LightLayer), made when a view first needs it. */
    [[nodiscard]] bool PrepareLayerProgram();

    scfa::gal::Device* mDevice = nullptr;
    bool mSupported = false;
    bool mGtaoPossible = false; // the GPU programs GTAO draws with exist (Direct3D 11, 12, Vulkan)
    std::shared_ptr<scfa::gal::GpuProgram> mCompute;
    std::string mRaySource; // the compute source, with SCFA_RAY_QUERY defined where the device traces rays (ren_RayAo)
    std::shared_ptr<scfa::gal::GpuProgram> mBake;
    std::shared_ptr<scfa::gal::GpuBuffer> mHeights;
    std::shared_ptr<scfa::gal::GpuBuffer> mTerrainShadow;
    const void* mBakedField = nullptr;
    std::uint64_t mBakedRevision = 0U;
    std::chrono::steady_clock::time_point mBakedAt{};
    float mBakedSun[3]{};
    std::int32_t mFieldWidth = 0;
    std::int32_t mFieldHeight = 0;
    std::uint32_t mShadowCellSize = 1U;
    std::uint32_t mShadowAcross = 0U;
    std::uint32_t mShadowDown = 0U;
    std::shared_ptr<scfa::gal::GpuProgram> mComposite;
    RayPointBuffer mTerms;
    std::shared_ptr<scfa::gal::GpuProgram> mPointCompute;
    std::shared_ptr<scfa::gal::GpuProgram> mPointComposite;
    bool mPointProgramsTried = false;
    std::shared_ptr<scfa::gal::GpuProgram> mLayerCompute;
    bool mLayerProgramTried = false;
    RayPointBuffer mPointTerms;
    RayPointLog mPointLog;
    std::uint32_t mPointFrame = 0U;
  };
} // namespace moho
