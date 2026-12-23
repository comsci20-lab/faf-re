// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

// Added in our engine implementation.
//
// `ren_SkySim`: a computed sky in place of the sky dome's colour gradient (SkySimShader.h). Air, haze and ozone
// scatter the map's sun; the zenith is brought to the map's own sky colour and the result is tinted towards the
// map's sky and horizon colours (`ren_SkySimTint`), so each map keeps its look. The map's cloud cards still draw
// over it. `ren_Clouds` adds a ray-marched cloud layer to it, drawn only above the horizon (so never over the ground
// or units), moving with game time. Direct3D 12 and Vulkan with compute; off by default. The two fixed tables are built
// once per device, the sky-view table when the sun moves; each frame costs one full-screen pass of two table reads per
// pixel.

#include <cstdint>
#include <memory>
#include <vector>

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
  class SkyDome;

  extern int ren_SkySim;
  extern int ren_Clouds;
  extern int ren_CloudsHalf;
  extern float ren_CloudShadows;
  extern int ren_SkySimDecals;

  class SkySim
  {
  public:
    [[nodiscard]] static SkySim& Get();

    /**
     * Draws the computed sky over the bound colour target's view at (`x`, `y`), `width` by `height` (the viewport must
     * be set to it). `seconds` is game time, which moves the clouds.
     */
    bool Render(const GeomCamera3& camera, const SkyDome& dome, float seconds, int x, int y, int width, int height);

    /**
     * `ren_Clouds`: the cloud layer over what the bound target holds, with the constants of the last `Render` (call
     * it after the map's sky decals, so the clouds cover them and the sun's disc). Returns whether it drew.
     */
    bool RenderClouds();

    /**
     * `ren_CloudShadows`: the clouds' shadows over the bound colour target from the bound depth, with this frame's sky
     * constants. Call it after the opaque meshes, before effects and water, with the view's viewport set.
     */
    void RenderCloudShadows(const GeomCamera3& camera, const Shadow* shadow);

    /**
     * The sky just over the horizon in 32 directions round the map as the last `Render` drew it (display values, one
     * float4 each, the first along +x turning towards +z), for the atmosphere's distance haze. Taking it clears it, so
     * a view whose sky was not drawn since (sky dome off, no terrain, another map) gets null.
     */
    [[nodiscard]] scfa::gal::GpuBuffer* TakeHorizonLight() noexcept;

  private:
    [[nodiscard]] bool IsSupported();

    scfa::gal::Device* mDevice = nullptr;
    bool mSupported = false;
    bool mTablesBuilt = false;
    float mSkyViewSun[3]{2.0f, 2.0f, 2.0f}; // the sun the sky-view table was made for; 2: none yet
    std::shared_ptr<scfa::gal::GpuProgram> mTransmittanceProgram;
    std::shared_ptr<scfa::gal::GpuProgram> mMultiScatterProgram;
    std::shared_ptr<scfa::gal::GpuProgram> mSkyViewProgram;
    std::shared_ptr<scfa::gal::GpuProgram> mSkyProgram;
    std::shared_ptr<scfa::gal::GpuProgram> mNoiseProgram;
    std::shared_ptr<scfa::gal::GpuProgram> mHorizonProgram;
    std::shared_ptr<scfa::gal::GpuProgram> mCloudsProgram;
    std::shared_ptr<scfa::gal::GpuProgram> mCloudsHalfProgram; // ren_CloudsHalf: the march
    std::shared_ptr<scfa::gal::GpuProgram> mCloudsUpProgram;   // and the blend up
    std::shared_ptr<scfa::gal::GpuBuffer> mCloudTerms;
    std::shared_ptr<scfa::gal::GpuProgram> mShadowProgram;
    std::shared_ptr<scfa::gal::GpuProgram> mShadowBlendProgram;
    std::shared_ptr<scfa::gal::GpuBuffer> mShadowTerms;
    std::uint32_t mShadowTermsCapacity = 0U;
    std::uint32_t mCloudTermsCapacity = 0U;
    std::vector<std::uint8_t> mLastConstants; // the last Render's constants, for RenderClouds
    std::shared_ptr<scfa::gal::GpuBuffer> mTransmittance;
    std::shared_ptr<scfa::gal::GpuBuffer> mMultiScatter;
    std::shared_ptr<scfa::gal::GpuBuffer> mSkyView;
    std::shared_ptr<scfa::gal::GpuBuffer> mNoise;
    std::shared_ptr<scfa::gal::GpuBuffer> mHorizon;
    bool mHorizonValid = false; // mHorizon holds the sky of a frame the computed sky was drawn in
  };
} // namespace moho
