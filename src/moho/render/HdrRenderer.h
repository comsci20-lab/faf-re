// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <chrono>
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
  class ID3DRenderTarget;

  extern int ren_Hdr;
  extern int ren_HdrCurve;
  extern float ren_HdrExposure;
  extern float ren_HdrKnee;
  extern int ren_HdrDebug;
  extern int ren_HdrUiExact;
  extern int ren_HdrAutoExposure;
  extern float ren_HdrAutoKey;
  extern float ren_HdrAutoMin;
  extern float ren_HdrAutoMax;
  extern float ren_HdrBloom;

  /**
   * Added in our engine implementation (`ren_Hdr`, issue #511): the first world view draws into a floating-point frame
   * (R16G16B16A16_FLOAT) instead of the 8-bit head, so light above white survives until one tone-map pass writes the
   * head. Direct3D 11, 12 and Vulkan (the backends whose gal programs have vertex pulling); off by default.
   *
   * Every world pass binds the head through the device's writer lock (`CD3DDevice::SetRenderTarget2`,
   * `GetWriterLock1`) and the water and effects read the view's frame copy (`WRenViewport::mPrimaryTargetLocks`).
   * `BeginView` swaps both for float targets of the head's size, so those passes draw unchanged; `EndView` maps
   * the float frame into the head over the current viewport and puts both back. The post passes (TAA, FXAA,
   * sharpening, grading), the view's overlay, the bloom and the interface then run on the 8-bit head as before.
   */
  class HdrRenderer
  {
  public:
    [[nodiscard]] static HdrRenderer& Get();

    /**
     * Starts the float frame for one world view on `head`, whose frame copy is `frameCopy`: the float frame starts as a
     * copy of what the head holds, and is bound with the head's depth.
     */
    bool BeginView(int head, std::shared_ptr<CD3DRenderTarget>& frameCopy);

    /** Maps the float frame into the head and restores the head and the frame copy. Does nothing if not begun. */
    void EndView();

    /**
     * Brackets an interface pass drawn in the world (range rings; playable boundary and `RenUI`): `BeginInterface`
     * copies the float frame into the head (free while the view runs; `EndView` overwrites it).
     */
    void BeginInterface();
    void EndInterface();

    /**
     * Cuts the interface's pixels (the mask's) to 1 again, from the frame as it is now. Called before the fog of war:
     * what the water added to a range ring may lie above 1, which the 8-bit head would have cut before the fog.
     */
    void CutInterface();

    /** Whether the float frame is bound now (between `BeginView` and `EndView`): light above white is kept. */
    [[nodiscard]] bool InView() const noexcept
    {
      return mInView;
    }

    /** Ends a view that `BeginView` started when the scope is left by any path (`EndView` is idempotent). */
    struct ViewScope
    {
      ~ViewScope()
      {
        HdrRenderer::Get().EndView();
      }
    };

  private:
    [[nodiscard]] bool IsSupported();
    [[nodiscard]] bool EnsureTargets(int width, int height);
    /** Meters the float frame and eases the automatic exposure; whether `mExposure` holds it for this frame. */
    [[nodiscard]] bool
    MeterExposure(scfa::gal::RenderTarget* scene, scfa::gal::RenderTarget* mask, const float view[4]);
    /** Spreads the float frame's light above white into the bloom levels; the largest one, or null without bloom. */
    [[nodiscard]] scfa::gal::RenderTarget* Bloom(scfa::gal::RenderTarget* scene);
    [[nodiscard]] bool EnsureBloomLevels();

    scfa::gal::Device* mDevice = nullptr;
    bool mSupported = false;
    std::shared_ptr<scfa::gal::GpuProgram> mProgram;
    std::shared_ptr<scfa::gal::GpuProgram> mMaskProgram;
    std::shared_ptr<scfa::gal::GpuProgram> mClampProgram;
    std::shared_ptr<scfa::gal::GpuProgram> mRecutProgram;
    std::shared_ptr<scfa::gal::GpuProgram> mMaskAddProgram; // a later pass: strength added to red
    std::shared_ptr<scfa::gal::GpuProgram> mMaskCutProgram; // a later pass: cut factors, red kept
    std::shared_ptr<scfa::gal::GpuProgram> mExposureProgram; // compute: the automatic exposure's meter
    // per head (0, 1), each metering its own view: one element, exposure, average, target, written
    std::shared_ptr<scfa::gal::GpuBuffer> mExposure[2];
    bool mExposureRestart[2] = {true, true};
    // ren_HdrBloom: halvings of the float frame, the light above white (WideBloomShader.h)
    static constexpr int kBloomLevels = 5;
    struct BloomLevel
    {
      std::shared_ptr<ID3DRenderTarget> target;
      int width = 0;
      int height = 0;
    };
    BloomLevel mBloomLevels[kBloomLevels];
    std::shared_ptr<scfa::gal::GpuProgram> mBloomDown;
    std::shared_ptr<scfa::gal::GpuProgram> mBloomHalve;
    std::shared_ptr<scfa::gal::GpuProgram> mBloomUp;
    std::chrono::steady_clock::time_point mExposureTime[2]{};
    int mWidth = 0;
    int mHeight = 0;
    // Outside a view: the float frame and the float frame copy. Inside one: the head's own lock and the view's
    // own frame copy, which `EndView` swaps back.
    std::shared_ptr<ID3DRenderTarget> mScene;
    std::shared_ptr<CD3DRenderTarget> mCopy;
    std::shared_ptr<CD3DRenderTarget>* mCopySlot = nullptr;
    std::shared_ptr<ID3DRenderTarget> mMask; // 8-bit, head-sized: the interface mask (red)
    bool mInterfaceBegun = false;
    bool mMaskReady = false; // this view's mask is written
    int mHead = -1;
    bool mInView = false;
  };
} // namespace moho
