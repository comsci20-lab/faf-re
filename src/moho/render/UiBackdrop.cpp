// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/render/UiBackdrop.h"

#include <atomic>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>

#include "scfa/core/utils/Logging.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/RenderProfiler.h"
#include "moho/console/CConCommand.h"
#include "moho/math/IVector2.h"
#include "moho/misc/ID3DDeviceResources.h"
#include "moho/render/CRenFrame.h"
#include "moho/render/ID3DRenderTarget.h"
#include "moho/render/ID3DVertexSheet.h"
#include "moho/render/ID3DVertexStream.h"
#include "moho/render/d3d/CD3DDevice.h"

namespace moho
{
  // The bloom's blur strength; frame.fx multiplies every blur pass by it.
  extern float ren_BloomBlurKernelScale;

  int ui_GlassBlur = 1;

  TConVar<int> gTConVar_ui_GlassBlur(
    "ui_GlassBlur",
    "Remastered UI look: 1 (default) blurs the world behind the glass panels, as in the design; 0 shows it sharp.",
    &ui_GlassBlur
  );

  bool ui_GlassDirect = true;

  TConVar<bool> gTConVar_ui_GlassDirect(
    "ui_GlassDirect",
    "Remastered UI look: 1 (default) draws the glass straight from the quarter-size blur, filtered up as it is read; "
    "0 first stretches the blur to a full-size copy every frame.",
    &ui_GlassDirect
  );

  bool ui_GlassOneDraw = true;

  TConVar<bool> gTConVar_ui_GlassOneDraw(
    "ui_GlassOneDraw",
    "Remastered UI look: 1 (default) draws the blur into every glass rectangle in one call; 0 draws it once per "
    "rectangle, through a viewport of its own.",
    &ui_GlassOneDraw
  );

  namespace
  {
    // The frame passes' pretransformed vertex: position, 1/w and two texture coordinates.
    constexpr int kFrameVertexFormat = 8;
    struct FrameVertex
    {
      float x;
      float y;
      float z;
      float rhw;
      float u0;
      float v0;
      float u1;
      float v1;
    };
    static_assert(sizeof(FrameVertex) == 0x20, "a frame vertex is eight floats");
    // Vertices of two triangles per glass rectangle.
    constexpr int kRectVertices = 6;
    constexpr int kMinRectSheetVertices = 64 * kRectVertices;

    // The bloom targets' format (CBloomRenderer::Init).
    constexpr int kTargetFormat = 2;
    // Horizontal and vertical passes of frame.fx's 7-tap blur on the quarter-size copy: about the design's blur.
    constexpr int kBlurPasses = 2;
    // Height of the bands along a cut corner, in pixels.
    constexpr int kCornerStep = 2;

    struct Backdrop
    {
      scfa::gal::Device* device = nullptr;
      int width = 0;
      int height = 0;
      bool failed = false;
      std::shared_ptr<ID3DRenderTarget> half;
      std::shared_ptr<ID3DRenderTarget> quarter[2];
      std::shared_ptr<ID3DRenderTarget> full;
      CRenFrame blurFrame;
      CRenFrame copyFrame;
      // Every glass rectangle's two triangles, refilled each frame.
      ID3DVertexSheet* rectSheet = nullptr;
      int rectSheetVertices = 0;
    };

    std::mutex gAreasLock;
    std::vector<UiBackdropArea> gAreas;
    // Frames drawn since the interface last reported its panels: a list nobody refreshes (the game's interface was
    // taken down) is dropped after a few frames rather than blurring places where no panel is any more.
    int gFramesSinceSet = 0;
    constexpr int kStaleFrames = 4;

    // Never destroyed: its targets must not be released after the device at exit.
    Backdrop& State()
    {
      static Backdrop* const state = new Backdrop();
      return *state;
    }

    std::shared_ptr<ID3DRenderTarget> NewTarget(
      const int width,
      const int height
    )
    {
      ID3DDeviceResources::RenderTargetHandle created{};
      D3D_GetDevice()->GetResources()->CreateRenderTarget(created, width, height, kTargetFormat);
      return created;
    }

    void Release(
      Backdrop& state
    )
    {
      state.half.reset();
      state.quarter[0].reset();
      state.quarter[1].reset();
      state.full.reset();
      state.blurFrame.ResetTransientResources();
      state.copyFrame.ResetTransientResources();
      state.blurFrame.SetTexture(0U, nullptr);
      state.copyFrame.SetTexture(0U, nullptr);
      if (state.rectSheet != nullptr) {
        state.rectSheet->Destroy();
        state.rectSheet = nullptr;
      }
      state.rectSheetVertices = 0;
      state.width = 0;
      state.height = 0;
    }

    bool Ensure(
      Backdrop& state,
      const int width,
      const int height
    )
    {
      scfa::gal::Device* const device = scfa::gal::Device::GetInstance();
      if (device != state.device) {
        Release(state);
        state.device = device;
        state.failed = false;
      }
      if (state.failed) {
        return false;
      }
      if (state.width == width && state.height == height && state.quarter[0] && (state.full || ui_GlassDirect)) {
        return true;
      }
      Release(state);
      const int halfWidth = std::max(width / 2, 1);
      const int halfHeight = std::max(height / 2, 1);
      const int quarterWidth = std::max(width / 4, 1);
      const int quarterHeight = std::max(height / 4, 1);
      state.half = NewTarget(halfWidth, halfHeight);
      state.quarter[0] = NewTarget(quarterWidth, quarterHeight);
      state.quarter[1] = NewTarget(quarterWidth, quarterHeight);
      // the full-size copy only where the blur is stretched to it first (ui_GlassDirect 0)
      if (!ui_GlassDirect) {
        state.full = NewTarget(width, height);
      }
      if (!state.half || !state.quarter[0] || !state.quarter[1] || (!ui_GlassDirect && !state.full)) {
        scfa::Logf("UI glass: the backdrop's targets (%dx%d) could not be created; ui_GlassBlur off", width, height);
        Release(state);
        state.failed = true;
        return false;
      }
      state.blurFrame.InitTransformedVerts(static_cast<float>(quarterWidth), static_cast<float>(quarterHeight));
      state.copyFrame.InitTransformedVerts(static_cast<float>(width), static_cast<float>(height));
      state.width = width;
      state.height = height;
      return true;
    }

    // Writes the rectangles as one triangle list; each corner reads the blur at its own place on the screen.
    bool FillRectSheet(
      Backdrop& state,
      const std::vector<UiBackdropRect>& rects,
      const int width,
      const int height
    )
    {
      const int vertexCount = static_cast<int>(rects.size()) * kRectVertices;
      if (vertexCount > state.rectSheetVertices) {
        if (state.rectSheet != nullptr) {
          state.rectSheet->Destroy();
          state.rectSheet = nullptr;
        }
        state.rectSheetVertices = 0;
        int capacity = kMinRectSheetVertices;
        while (capacity < vertexCount) {
          capacity *= 2;
        }
        ID3DDeviceResources* const resources = D3D_GetDevice()->GetResources();
        CD3DVertexFormat* const vertexFormat = resources->GetVertexFormat(kFrameVertexFormat);
        if (vertexFormat == nullptr) {
          return false;
        }
        state.rectSheet = resources->NewVertexSheet(1U, capacity, vertexFormat);
        if (state.rectSheet == nullptr) {
          return false;
        }
        state.rectSheetVertices = capacity;
      }
      ID3DVertexStream* const stream = state.rectSheet->GetVertStream(0U);
      auto* out = static_cast<FrameVertex*>(stream->Lock(0, vertexCount, false, true));
      if (out == nullptr) {
        return false;
      }
      const float screenWidth = static_cast<float>(width);
      const float screenHeight = static_cast<float>(height);
      for (const UiBackdropRect& rect : rects) {
        const float left = static_cast<float>(rect.left);
        const float top = static_cast<float>(rect.top);
        const float right = static_cast<float>(rect.right);
        const float bottom = static_cast<float>(rect.bottom);
        const auto corner = [&](const float x, const float y) {
          const float u = x / screenWidth;
          const float v = y / screenHeight;
          return FrameVertex{x - 0.5f, y - 0.5f, 1.0f, 1.0f, u, v, u, v};
        };
        const FrameVertex topLeft = corner(left, top);
        const FrameVertex topRight = corner(right, top);
        const FrameVertex bottomLeft = corner(left, bottom);
        const FrameVertex bottomRight = corner(right, bottom);
        *out++ = topLeft;
        *out++ = topRight;
        *out++ = bottomLeft;
        *out++ = topRight;
        *out++ = bottomRight;
        *out++ = bottomLeft;
      }
      stream->Unlock();
      return true;
    }
  } // namespace

  namespace
  {
    // Written by the render frame, read by the interface's Lua.
    std::atomic<bool> gWorldDrawn{true};
  } // namespace

  void UI_NoteWorldDrawn(
    const bool drawn
  )
  {
    gWorldDrawn.store(drawn, std::memory_order_relaxed);
  }

  bool UI_WorldDrawn()
  {
    return gWorldDrawn.load(std::memory_order_relaxed);
  }

  void UI_SetBackdropAreas(
    std::vector<UiBackdropArea> areas
  )
  {
    const std::lock_guard<std::mutex> lock(gAreasLock);
    gAreas = std::move(areas);
    gFramesSinceSet = 0;
  }

  void REN_RenderUiBackdrop(
    const int head
  )
  {
    if (head != 0 || ui_GlassBlur == 0) {
      return;
    }
    std::vector<UiBackdropRect> rects;
    CD3DDevice* const device = D3D_GetDevice();
    const int width = device->GetHeadWidth(static_cast<unsigned int>(head));
    const int height = device->GetHeadHeight(static_cast<unsigned int>(head));
    {
      const std::lock_guard<std::mutex> lock(gAreasLock);
      if (++gFramesSinceSet > kStaleFrames) {
        gAreas.clear();
      }
      for (const UiBackdropArea& area : gAreas) {
        for (const UiBackdropRect& rect : UI_BackdropRects(area, width, height, kCornerStep)) {
          rects.push_back(rect);
        }
      }
    }
    Backdrop& state = State();
    if (rects.empty() || width < 8 || height < 8 || !Ensure(state, width, height)) {
      return;
    }

    moho::math::Vector2i savedPos{};
    moho::math::Vector2i savedSize{};
    float savedMinZ = 0.0f;
    float savedMaxZ = 1.0f;
    device->GetView(&savedPos, &savedSize, &savedMinZ, &savedMaxZ);
    std::shared_ptr<CD3DDepthStencil> activeDepthStencil;
    ID3DDepthStencil* const depthStencil = device->GetDepthStencil(activeDepthStencil).get();

    // The world, halved twice.
    std::shared_ptr<ID3DRenderTarget> backBuffer;
    device->GetWriterLock1(backBuffer, head);
    if (!backBuffer) {
      return;
    }
    {
      const scfa::gal::RenderProfileScope profileDown("GlassDown");
      device->SetViewRect(backBuffer.get(), state.half.get(), nullptr, nullptr);
      device->SetViewRect(state.half.get(), state.quarter[0].get(), nullptr, nullptr);
    }

    // Blurred at quarter size by the bloom's blur at unit strength, then stretched back to full size.
    const int quarterWidth = std::max(width / 4, 1);
    const int quarterHeight = std::max(height / 4, 1);
    moho::math::Vector2i origin{0, 0};
    moho::math::Vector2i quarterSize{quarterWidth, quarterHeight};
    const float bloomScale = ren_BloomBlurKernelScale;
    ren_BloomBlurKernelScale = 1.0f;
    std::optional<scfa::gal::RenderProfileScope> profileBlur(std::in_place, "GlassBlur");
    for (int pass = 0; pass < kBlurPasses; ++pass) {
      device->SetRenderTarget1(state.quarter[1].get(), depthStencil, false, 0, 1.0f, 0);
      device->SetViewport(&origin, &quarterSize, 0.0f, 1.0f);
      state.blurFrame.mName = "TBlurHorizontal";
      state.blurFrame.SetTexture(0U, state.quarter[0]);
      state.blurFrame.Render(quarterWidth, quarterHeight);

      device->SetRenderTarget1(state.quarter[0].get(), depthStencil, false, 0, 1.0f, 0);
      device->SetViewport(&origin, &quarterSize, 0.0f, 1.0f);
      state.blurFrame.mName = "TBlurVertical";
      state.blurFrame.SetTexture(0U, state.quarter[1]);
      state.blurFrame.Render(quarterWidth, quarterHeight);
    }
    ren_BloomBlurKernelScale = bloomScale;
    profileBlur.reset();
    const scfa::gal::RenderProfileScope profileDraw("GlassDraw");
    // Changed in our engine implementation: the glass reads the quarter-size blur itself unless asked for the copy.
    const bool direct = ui_GlassDirect || !state.full;
    if (!direct) {
      device->SetViewRect(state.quarter[0].get(), state.full.get(), nullptr, nullptr);
    }

    // Into the glass shapes on the back buffer: all rectangles in one draw over the whole screen, or each one as a
    // viewport the blur is drawn through.
    device->SetRenderTarget2(head, false, 0, 1.0f, 0);
    state.copyFrame.mName = "TFrame";
    state.copyFrame.SetTexture(0U, direct ? state.quarter[0] : state.full);
    if (ui_GlassOneDraw && FillRectSheet(state, rects, width, height)) {
      moho::math::Vector2i screenSize{width, height};
      device->SetViewport(&origin, &screenSize, 0.0f, 1.0f);
      state.copyFrame.RenderList(width, height, state.rectSheet, static_cast<int>(rects.size()) * kRectVertices);
      device->SetViewport(&savedPos, &savedSize, savedMinZ, savedMaxZ);
      return;
    }
    for (const UiBackdropRect& rect : rects) {
      moho::math::Vector2i pos{rect.left, rect.top};
      moho::math::Vector2i size{rect.right - rect.left, rect.bottom - rect.top};
      device->SetViewport(&pos, &size, 0.0f, 1.0f);
      state.copyFrame.Render(width, height);
    }
    device->SetViewport(&savedPos, &savedSize, savedMinZ, savedMaxZ);
  }

  void REN_ReleaseUiBackdrop()
  {
    Backdrop& state = State();
    Release(state);
    state.device = nullptr;
    state.failed = false;
  }
} // namespace moho
