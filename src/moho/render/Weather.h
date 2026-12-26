// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation.
//
// `ren_Weather`: rain, snow and storms drawn by the client on any map (WeatherShader.h): falling drops or flakes in
// a box round the camera, wet ground with puddles, snow on upward-facing ground, lightning flashes and dimmer light
// in rain. Wetness and snow build up and fade over `ren_WeatherRampSeconds` of wall-clock time. Nothing here reads
// or changes the sim: its randomness comes from the particle index and the wall clock. Direct3D 12 and Vulkan with
// compute, or depth-tested geometry on Direct3D 9. Off by default. `ren_Weather` 4 and 5 take the kind from the map
// environment (Environment.h): the map's or its scripts' weather, or weather that changes by itself.

#include <array>
#include <cstdint>
#include <memory>
#include <random>
#include <vector>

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
  class IWldTerrainRes;
  class Shadow;
  class TerrainCommon;
  class CD3DPrimBatcher;

  extern int ren_Weather;

  /** The terrain effect was built with the ground's snow pass (`TWeatherSnow`, WeatherSnow.h); the effect loader sets
   * it. */
  void SetSnowGroundBuilt(bool built);
  [[nodiscard]] bool SnowGroundBuilt();

  class Weather
  {
  public:
    [[nodiscard]] static Weather& Get();

    /** `ren_Weather` is on, or wetness or snow from earlier weather is still fading; and the renderer can draw it. */
    [[nodiscard]] bool IsActive();
    // How much snow lies, 0 to 1 (it builds up and melts over ren_WeatherRampSeconds).
    [[nodiscard]] float SnowCover() const noexcept
    {
      return mSnow;
    }

    /** Wet ground is drawn from the frame's own colours this frame: `RenderSurface` wants the frame. */
    [[nodiscard]] bool WantsFrame() const noexcept
    {
      return mWetness > 0.0f && !mUseQuads;
    }

    /** How much rain or snow is in the air now, 0 to 1, coming and going over a few seconds. */
    [[nodiscard]] float Falling() const noexcept
    {
      return mFalling;
    }

    /**
     * The factor the sun's shadow puts on the frame's colour of lying snow, per colour. The snow has its own light, so
     * it is not the ground's (GroundLightInShadow).
     */
    [[nodiscard]] static std::array<float, 3> SnowInShadow(const IWldTerrainRes& terrain);

    // How far lying snow stands over the ground at most, in world units (WeatherSnowDepthAt in WeatherSnow.h).
    [[nodiscard]] float SnowHeight() const noexcept
    {
      return mSnow * 0.155f;
    }

    /**
     * The snow on the ground (WeatherSnow.h), on the terrain mesh. Call it after the opaque meshes and before the
     * passes that light or shade the frame (ambient occlusion, dynamic lights, cloud shadows), so they fall on the
     * snow.
     */
    void RenderGroundSnow(const GeomCamera3& camera, TerrainCommon& terrainMesh);

    /**
     * Wet ground, puddles, snow cover, the flash and the dimmer light, over the bound colour target from the bound
     * depth. Call it with the view's viewport set, after the opaque meshes and before effects and water. With
     * `shadow`, this frame's sun shadow falls on the snow on units. `frame` is the bound colour target, whose colour
     * wet ground is worked out from before anything is drawn into it; null leaves the ground's colour as it is.
     */
    void RenderSurface(
      const GeomCamera3& camera,
      int x,
      int y,
      int width,
      int height,
      TerrainCommon& terrainMesh,
      const Shadow* shadow,
      scfa::gal::RenderTarget* frame
    );

    /**
     * The rain on the sea and lakes: ripples up close, glitter further out, added over the water. Call it after the
     * water with the same view as `RenderSurface` this frame.
     */
    void RenderWaterRain(const GeomCamera3& camera);

    /** The falling rain or snow, depth-tested against the scene. `zoom` is the camera's distance to its focus. */
    void RenderPrecipitation(
      const GeomCamera3& camera,
      float zoom,
      int x,
      int y,
      int width,
      int height,
      CD3DPrimBatcher* batcher
    );

  private:
    [[nodiscard]] bool IsSupported();
    /** Advances wetness, snow cover and the flash to the wall clock, once per frame. */
    void Advance();
    /** The map's heights packed two per element, uploaded when the heightfield changes; false when there is none. */
    void PrepareHeights();

    scfa::gal::Device* mDevice = nullptr;
    bool mSupported = false;
    bool mUseQuads = false;
    std::shared_ptr<scfa::gal::GpuProgram> mSurface;
    std::shared_ptr<scfa::gal::GpuProgram> mWaterRain;
    std::shared_ptr<scfa::gal::GpuProgram> mComposite;
    std::shared_ptr<scfa::gal::GpuProgram> mSpecular; // the wet surface's reflected light, added
    std::shared_ptr<scfa::gal::GpuProgram> mPrecipitation;
    std::shared_ptr<scfa::gal::GpuBuffer> mSurfaceBuffer;
    std::uint32_t mSurfaceCapacity = 0U;
    alignas(16) std::uint8_t mLastSurface[576]{}; // this frame's surface constants, for RenderWaterRain
    bool mLastSurfaceValid = false;
    bool mGroundSnowDrawn = false; // this frame's ground snow pass drew, so RenderSurface leaves the ground to it
    std::shared_ptr<scfa::gal::GpuBuffer> mHeights;
    std::shared_ptr<scfa::gal::GpuProgram> mFieldInfoProgram;
    std::shared_ptr<scfa::gal::GpuBuffer> mFieldInfo; // slope and hollowness per 2 units (WeatherShader.h FieldInfoCS)
    const void* mHeightsField = nullptr;
    std::uint64_t mHeightsRevision = ~0ULL;
    std::int32_t mFieldWidth = 1;
    std::int32_t mFieldHeight = 1;

    // State on the wall clock.
    double mLastSeconds = -1.0;
    double mSeconds = 0.0; // since the first frame with weather, for the particles
    float mWetness = 0.0f;
    float mSnow = 0.0f;
    float mFlash = 0.0f;
    float mFalling = 0.0f;
    double mNextFlash = 0.0;
    std::mt19937 mRandom{20261130U};
  };
} // namespace moho
