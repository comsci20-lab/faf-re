// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

// Added in our engine implementation (`ren_Grass`): tufts of grass blades on grassy ground near the camera
// (GrassCoverShader.h). A compute pass lists the tufts in view each frame and one instanced draw, its count read from
// the GPU, draws them. Direct3D 12 and Vulkan; off by default.

#include <cstdint>
#include <memory>

namespace scfa::gal
{
  class Device;
  class GpuBuffer;
  class GpuProgram;
  class RenderTarget;
} // namespace scfa::gal

namespace moho
{
  class CD3DRenderTarget;
  class CHeightField;
  class StratumMaterial;
  struct GeomCamera3;

  extern int ren_Grass;

  class GrassCover
  {
  public:
    [[nodiscard]] static GrassCover& Get();

    /** `ren_Grass` is on and the renderer reads the bound depth in a dispatch and draws by indirect counts. */
    [[nodiscard]] bool IsActive();

    /**
     * Lists the tufts in view and draws them into the bound colour and depth targets over the view at (`x`, `y`),
     * `width` by `height`, then shades the grassy ground past them as a meadow (ren_GrassCarpet). `frame` is a copy of
     * the lit colour so far (read, never the bound target); `field` the drawn heightfield; `strata` the map's layers
     * and their masks (null: the lit colour alone says where grass grows); `waterLevel` very low without water.
     */
    void Render(
      const GeomCamera3& camera,
      scfa::gal::RenderTarget& frame,
      CHeightField& field,
      StratumMaterial* strata,
      float waterLevel,
      int x,
      int y,
      int width,
      int height
    );

    /**
     * Before the ground draws for the head `head` over the view at (`x`, `y`), `width` by `height`: forgets last
     * frame's decal marks. The two captures below then mark where this frame's decals lie.
     */
    void BeginFrame(int head, int x, int y, int width, int height);

    /** The terrain pass, just before its decals: a copy of the ground so far; the bound target is put back. */
    void CaptureBeforeDecals();

    /** Just after the terrain pass's decals: marks where they changed the ground; the bound target is put back. */
    void CaptureAfterDecals();

    /** The device's targets go (a reset, a new size): the copies are made again when next wanted. */
    void ReleaseTargets();

  private:
    bool UploadHeights(CHeightField& field);
    bool CopyHead(std::shared_ptr<CD3DRenderTarget>& into);

    scfa::gal::Device* mDevice = nullptr;
    bool mSupported = false;
    std::shared_ptr<scfa::gal::GpuProgram> mClear;
    std::shared_ptr<scfa::gal::GpuProgram> mCull;
    std::shared_ptr<scfa::gal::GpuProgram> mDraw;
    std::shared_ptr<scfa::gal::GpuBuffer> mArgs;
    std::shared_ptr<scfa::gal::GpuBuffer> mTufts;
    std::uint32_t mTuftCapacity = 0U;
    std::shared_ptr<scfa::gal::GpuBuffer> mHeights;
    const CHeightField* mHeightsField = nullptr;
    std::uint64_t mHeightsRevision = ~0ULL;
    std::int32_t mFieldWidth = 0; // samples of the uploaded (coarse) field across and down
    std::int32_t mFieldHeight = 0;
    std::int32_t mFieldStride = 1; // world units between its samples

    std::shared_ptr<scfa::gal::GpuProgram> mMaskProgram;
    std::shared_ptr<scfa::gal::GpuProgram> mCarpetProgram; // the meadow past the tufts: a factor per pixel
    std::shared_ptr<scfa::gal::GpuProgram> mCarpetDraw;    // multiplies the frame by it
    std::shared_ptr<scfa::gal::GpuBuffer> mCarpet;
    std::uint32_t mCarpetCapacity = 0U;
    std::shared_ptr<scfa::gal::GpuBuffer> mMask;
    std::uint32_t mMaskCapacity = 0U;
    std::shared_ptr<CD3DRenderTarget> mBeforeDecals;
    std::shared_ptr<CD3DRenderTarget> mAfterDecals;
    int mCopyWidth = 0; // the size the two copies were made at
    int mCopyHeight = 0;
    int mHead = -1;
    int mView[4]{}; // x, y, width, height of the view BeginFrame named
    bool mCapturedBefore = false;
    bool mMaskValid = false;
  };
} // namespace moho
