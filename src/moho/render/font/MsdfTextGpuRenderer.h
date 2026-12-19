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
#include <vector>

#include <memory>
#include "moho/math/VMatrix4.h"
#include "moho/render/d3d/CD3DPrimBatcher.h"
#include "moho/ui/UiShape.h"

namespace scfa::gal
{
  class EffectTechnique;
  class GpuBuffer;
  class GpuProgram;
  class Texture;
} // namespace scfa::gal

namespace moho
{
  class CD3DDynamicTextureSheet;

  /// `ren_GpuText`: draw MSDF text through MsdfTextGpuRenderer when the backend can (-1 auto, 1 force, 0 never).
  extern int ren_GpuText;
  /// `ren_GpuUiQuads`: image quads join the same draw as the text; off, each break between them is a draw.
  extern bool ren_GpuUiQuads;

  /** One quad (`QuadInstance` in the shader). Corners in `DrawQuad` order. */
  struct MsdfUiQuad
  {
    float mX[4] = {};
    float mY[4] = {};
    float mU[4] = {};
    float mV[4] = {};
    std::uint32_t mColor[4] = {}; // ARGB
    float mZ = 0.0f;
    float mPixelRange = 0.0f; // screen pixels covered by the distance range; 0 for an image quad
    std::uint32_t mKind = 0u; // 0 image or glyph, 1 vector shape (UiShape.h)
    std::uint32_t mShape = 0u; // the shape's place among this draw's shapes
  };
  static_assert(sizeof(MsdfUiQuad) == 96, "MsdfUiQuad must match QuadInstance");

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

    void AddGlyph(const MsdfUiQuad& glyph);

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

    /** Draws the pending quads. */
    void Flush();

  private:
    /** Pending quads keep to one batcher and its matrices. */
    void PrepareFor(CD3DPrimBatcher& batcher);
    void Push(const MsdfUiQuad& quad);
    /** The current technique is the interface's, so quads may join the list. */
    [[nodiscard]] bool TechniqueAllowsQuads();

    std::shared_ptr<scfa::gal::GpuProgram> mProgram;
    std::shared_ptr<scfa::gal::GpuBuffer> mBuffer;
    std::shared_ptr<scfa::gal::GpuBuffer> mShapeBuffer;
    std::vector<MsdfUiQuad> mPending;
    std::vector<UiShapeGpu> mPendingShapes;
    std::uint32_t mNextShape = 0u;              // where the next shape upload goes in its buffer
    std::shared_ptr<scfa::gal::Texture> mPage;  // the MSDF atlas page
    CD3DPrimBatcher* mBatcher = nullptr;        // whose atlas and matrices the pending quads use
    VMatrix4 mComposite{};
    float mAlphaMultiplier = 1.0f;
    std::uint32_t mNextQuad = 0u; // where the next upload goes in the buffer
    // The last technique seen by QueueImageQuad and whether quads may join under it. Selecting a technique
    // makes a new object, so this compares by pointer once and by name only when that changes.
    std::shared_ptr<scfa::gal::EffectTechnique> mCheckedTechnique;
    bool mCheckedTechniqueAllowsQuads = false;
    bool mInitialized = false;
    bool mSupported = false;
  };

  /** Set while quads are pending, so the calls that have to flush cost one load when none are. */
  extern bool gMsdfTextPending;

  void MSDF_FlushPendingTextSlow();

  inline void MSDF_FlushPendingText()
  {
    if (gMsdfTextPending) {
      MSDF_FlushPendingTextSlow();
    }
  }
} // namespace moho
