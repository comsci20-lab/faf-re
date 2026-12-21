// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

// Added in our engine implementation: the interface as one instanced draw (`ren_GpuText`, `ren_GpuUiQuads`,
// issue #307).
//
// Text has to stay in the painter's order with the images around it, or a dialog's text would show through
// the dialog on top of it. So both go in one list: each glyph and each image quad is one 96-byte record in a
// GPU buffer, in the order they were submitted, and the shader pulls six vertices per record. A record with
// a distance range reads the MSDF atlas page and takes coverage from the median of its channels; one without
// reads the prim batcher's atlas. All fonts share that page, so a change of font or size doesn't split the
// draw, and a pass of the interface is one draw unless something else has to draw in the middle of it. A record
// of kind 1 is a vector shape (UiShape.h): its parameters sit in a second buffer, and the pixel shader evaluates
// the shape's distance field over the quad, so panels, light tubes and their glow need no texture either.
//
// `MSDF_FlushPendingText` draws the list. Everything that could draw after it calls that first: the prim
// batcher's Flush, Setup and matrix setters, the device's draws, effect and technique changes, render targets
// and Refresh. A backend without vertex pulling, Direct3D 9 among them, draws through the prim batcher.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <memory>
#include "moho/math/VMatrix4.h"
#include "moho/render/d3d/CD3DPrimBatcher.h"
#include "moho/ui/UiRasterCache.h"
#include "moho/ui/UiShape.h"

namespace scfa::gal
{
  class EffectTechnique;
  class GpuBuffer;
  class GpuProgram;
  class RenderTarget;
  class Texture;
} // namespace scfa::gal

namespace moho
{
  class CD3DDynamicTextureSheet;
  class ID3DRenderTarget;
  class UiVecPack;

  /// `ren_GpuText`: draw MSDF text through MsdfTextGpuRenderer when the backend can (-1 auto, 1 force, 0 never).
  extern int ren_GpuText;
  /// `ren_GpuUiQuads`: image quads join the same draw as the text; off, each break between them is a draw.
  extern bool ren_GpuUiQuads;
  extern bool ren_GpuUiRgbaQuads;
  extern bool ren_UiSvgPictures;
  /// `ren_UiRasterCache`: unchanging vector shapes and pictures are drawn once into a texture and read from it.
  extern bool ren_UiRasterCache;

  /** One quad (`QuadInstance` in the shader). Corners in `DrawQuad` order. */
  struct MsdfUiQuad
  {
    float mX[4] = {};
    float mY[4] = {};
    float mU[4] = {};
    float mV[4] = {};
    std::uint32_t mColor[4] = {}; // ARGB
    float mZ = 0.0f;
    float mPixelRange = 0.0f;  // screen pixels covered by the distance range; 0 for an image quad
    std::uint32_t mKind = 0u;  // 0 image or glyph, 1 vector shape (UiShape.h), 2 vector picture (UiVecPack.h),
                               // 3 a shape and 4 a picture read from the raster cache (UiRasterCache.h)
    std::uint32_t mShape = 0u; // the shape's place among this draw's shapes; a picture's index in the pack
  };
  static_assert(sizeof(MsdfUiQuad) == 96, "MsdfUiQuad must match QuadInstance");

  /// `ui_RetainedDraw`: a control's vector pieces read from the raster cache are queued again as they were while
  /// nothing they are made from changed, instead of being worked out and looked up each frame.
  extern bool ui_RetainedDraw;

  /**
   * Added in our engine implementation: the quads one control queued when every piece came from the raster cache,
   * with the cache tickets they read, to queue again unchanged (MsdfTextGpuRenderer::Replay).
   */
  struct MsdfRetained
  {
    std::vector<MsdfUiQuad> quads;
    std::vector<UiRasterCache::Ticket> tickets;
    scfa::Rect2f clip{};
    bool clipped = false;
    bool valid = false;
  };

  /**
   * Added in our engine implementation: one string's glyph quads (MsdfRetained) and everything they were made from,
   * so the same string drawn the same way is queued again (CD3DFont::RenderRetained).
   */
  struct MsdfRetainedText
  {
    MsdfRetained quads;
    std::string text;
    std::uint32_t inputs[16] = {};
    const void* font = nullptr;
    const void* pageTexture = nullptr;
    std::shared_ptr<CD3DDynamicTextureSheet> page;
    float cursor[3] = {};
  };

  class MsdfTextGpuRenderer
  {
  public:
    [[nodiscard]] static MsdfTextGpuRenderer& Get();

    /** `ren_GpuText` is on and the backend can draw this path (creates it on first use). */
    [[nodiscard]] bool IsActive();

    /**
     * Starts a string's glyphs from this atlas page, with this batcher's matrices and alpha multiplier.
     * False, having added nothing, when the page has no texture.
     */
    [[nodiscard]] bool BeginString(CD3DPrimBatcher& batcher, const std::shared_ptr<CD3DDynamicTextureSheet>& page);

    /**
     * Queues one glyph; with clip set it is cut to that screen rectangle first (non-axis-aligned quads are
     * AABB-culled or left unchanged).
     */
    void AddGlyph(const MsdfUiQuad& glyph, const scfa::Rect2f* clip = nullptr);

    /**
     * Adds an image quad whose vertices already have their atlas coordinates. False when it has to go
     * through the batcher: the path is off, or the caller draws with a technique other than the UI's.
     */
    [[nodiscard]] bool QueueImageQuad(
      CD3DPrimBatcher& batcher,
      const CD3DPrimBatcher::Vertex& topLeft,
      const CD3DPrimBatcher::Vertex& topRight,
      const CD3DPrimBatcher::Vertex& bottomRight,
      const CD3DPrimBatcher::Vertex& bottomLeft
    );

    /**
     * Adds one vector shape (`UiShapeBuild`'s result) tinted by `color` (ARGB). False when it has to be drawn
     * some other way: the path is off, or the caller draws with a technique other than the UI's.
     */
    [[nodiscard]] bool QueueShape(CD3DPrimBatcher& batcher, const UiShapeQuad& shape, std::uint32_t color);

    /**
     * Adds picture `picture` of the interface's vector pack (UI_GetVecPack) over left, top, right, bottom in screen
     * pixels, `color` (ARGB) its currentColor and alpha. False when the path is off, no pack is loaded or the index
     * is out of range: the caller draws it some other way. Its strokes are `strokeScale` times as wide as packed.
     * With `luaSerial` (not 0) it draws that Lua-made picture (UiVecLuaPictures.h) instead of `picture`; `uv`
     * (u0, v0, u1, v1 over the picture, as a bitmap's SetUV) shows only that part of it, null for all.
     */
    [[nodiscard]] bool QueuePicture(
      CD3DPrimBatcher& batcher,
      std::uint32_t picture,
      float left,
      float top,
      float right,
      float bottom,
      std::uint32_t color,
      float strokeScale = 1.0f,
      std::uint32_t luaSerial = 0u,
      const float* uv = nullptr
    );

    /**
     * Added in our engine implementation: the next QueueShape and QueuePicture calls are recorded into `into` until
     * EndRetain, which keeps the record only when they were `drawn` and every piece came from the raster cache.
     */
    void BeginRetain(MsdfRetained& into, const CD3DPrimBatcher& batcher, bool fromCache = true);
    void EndRetain(bool drawn);

    /**
     * Added in our engine implementation: queues `retained` again when every piece is still in the raster cache and
     * the batcher clips and transforms as it did; false, having queued nothing, when the caller must queue anew.
     */
    [[nodiscard]] bool Replay(CD3DPrimBatcher& batcher, MsdfRetained& retained);

    /**
     * Added in our engine implementation: queues a string's recorded glyph quads again from atlas page `page`, when
     * the batcher clips as it did; false, having queued nothing, when the string must be drawn anew.
     */
    [[nodiscard]] bool
    ReplayText(CD3DPrimBatcher& batcher, const std::shared_ptr<CD3DDynamicTextureSheet>& page, MsdfRetained& retained);

    /** Draws the pending quads. */
    void Flush();

    /**
     * Added in our engine implementation: draws the pieces queued for the raster cache into its texture, before an
     * interface pass; `head`'s target is bound again after.
     */
    void DrawRasterCache(int head);

    /** Added in our engine implementation: a frame was presented (the streamed rings' frame window moves on). */
    void FramePresented();

  private:
    /** A piece to draw into the raster cache: the shape or picture, and where its pixels start on the screen. */
    struct CacheJob
    {
      UiShapeQuad shape{};
      bool picture = false;
      std::uint32_t pictureIndex = 0u;
      std::uint32_t luaSerial = 0u; // a Lua-made picture's serial (UiVecLuaPictures.h), its index looked up when drawn
      float strokeScale = 1.0f;
      std::uint32_t color = 0u;
      float rect[4] = {};                     // a picture's left, top, right, bottom on the screen
      float uv[4] = {0.0f, 0.0f, 1.0f, 1.0f}; // the part of the picture shown there
      float originX = 0.0f;
      float originY = 0.0f;
    };

    /** Draws the pending quads with `program`, `composite` and `cacheMode` (the shader's CacheMode). */
    void DrawPending(scfa::gal::GpuProgram* program, const VMatrix4& composite, float alpha, std::uint32_t cacheMode);
    /** Pending quads keep to one batcher and its matrices. */
    void PrepareFor(CD3DPrimBatcher& batcher);
    /** The file pack `pack` and the Lua-made pictures' pack on the GPU as they are now; false when it can't be. */
    [[nodiscard]] bool UploadVecPacks(const UiVecPack& pack);
    void Push(const MsdfUiQuad& quad);
    /** The current technique is the interface's, so quads may join the list. */
    [[nodiscard]] bool TechniqueAllowsQuads();

    std::shared_ptr<scfa::gal::GpuProgram> mProgram;
    std::shared_ptr<scfa::gal::GpuProgram> mCacheProgram; // the same shaders, written as they are into the cache
    std::shared_ptr<scfa::gal::GpuProgram> mSlimProgram;  // without the shapes' and pictures' own shading
    std::shared_ptr<scfa::gal::GpuBuffer> mBuffer;
    std::shared_ptr<scfa::gal::GpuBuffer> mShapeBuffer;
    // The vector pack as uploaded once (UiVecPack.h), and which UI_SetVecPack it holds; a one-element stand-in
    // while there is none, so the slot is never empty.
    std::shared_ptr<scfa::gal::GpuBuffer> mVecBuffer;
    std::shared_ptr<scfa::gal::GpuBuffer> mVecStandIn;
    std::uint32_t mVecGeneration = 0u;
    // the Lua-made pictures' pack after the file pack in mVecBuffer (mVecCapacity words), as last uploaded
    std::shared_ptr<const UiVecPack> mLuaPack;
    std::uint32_t mLuaGeneration = ~0u;
    std::uint32_t mVecCapacity = 0u;
    std::vector<MsdfUiQuad> mPending;
    std::vector<UiShapeGpu> mPendingShapes;
    bool mPendingDirect = false; // a pending quad works a shape or picture out in the shader
    // The streamed rings (ren_UiStreamBuffers): what the frame being recorded and those in flight used of each, and
    // copied rings for a draw that would reach that.
    static constexpr int kStreamFrames = 4;
    bool mStreamed = false;
    std::uint32_t mFrameQuads[kStreamFrames] = {};
    std::uint32_t mFrameShapes[kStreamFrames] = {};
    int mFrameSlot = 0;
    std::shared_ptr<scfa::gal::GpuBuffer> mCopiedBuffer;
    std::shared_ptr<scfa::gal::GpuBuffer> mCopiedShapeBuffer;
    std::uint32_t mCopiedNextQuad = 0u;
    std::uint32_t mCopiedNextShape = 0u;
    std::uint32_t mNextShape = 0u;             // where the next shape upload goes in its buffer
    std::shared_ptr<scfa::gal::Texture> mPage; // the MSDF atlas page
    CD3DPrimBatcher* mBatcher = nullptr;       // whose atlas and matrices the pending quads use
    VMatrix4 mComposite{};
    float mAlphaMultiplier = 1.0f;
    std::uint32_t mNextQuad = 0u; // where the next upload goes in the buffer
    // The last technique seen by QueueImageQuad and whether quads may join under it. Selecting a technique
    // makes a new object, so this compares by pointer once and by name only when that changes.
    std::shared_ptr<scfa::gal::EffectTechnique> mCheckedTechnique;
    bool mCheckedTechniqueAllowsQuads = false;
    // The raster cache: its texture, what is in it, and the pieces to draw into it before the next pass.
    std::shared_ptr<ID3DRenderTarget> mCacheTarget;
    std::shared_ptr<scfa::gal::RenderTarget> mCacheSurface;
    UiRasterCache mCache;
    std::vector<CacheJob> mCacheJobs;
    std::string mCacheKey;
    bool mCacheFailed = false;          // its texture could not be made: everything is drawn directly
    MsdfRetained* mRetaining = nullptr; // BeginRetain's record, and whether all it got came from the cache
    bool mRetainCached = false;
    bool mInitialized = false;
    bool mSupported = false;
  };

  /** Set while quads are pending, so the calls that have to flush cost one load when none are. */
  extern bool gMsdfTextPending;

  void MSDF_FlushPendingTextSlow();

  /** Added in our engine implementation: MsdfTextGpuRenderer::DrawRasterCache, once the path exists. */
  void MSDF_DrawRasterCache(int head);

  /** Added in our engine implementation: MsdfTextGpuRenderer::FramePresented. */
  void MSDF_FramePresented();

  inline void MSDF_FlushPendingText()
  {
    if (gMsdfTextPending) {
      MSDF_FlushPendingTextSlow();
    }
  }
} // namespace moho
