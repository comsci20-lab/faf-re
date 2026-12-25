// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include <memory>
#include "legacy/containers/String.h"

namespace moho
{
  class ID3DVertexSheet;
  class ID3DRenderTarget;

  class CRenFrame
  {
  public:
    /**
     * Initializes frame-pass name/state lanes and clears dynamic frame-sheet storage.
     */
    CRenFrame();

    /**
     * Releases dynamic frame-sheet ownership and destroys frame-pass texture slots.
     */
    ~CRenFrame();

    /**
     * Assigns the frame pass render-target texture into the primary texture lane.
     */
    void SetTexture(unsigned int textureSlot, std::shared_ptr<ID3DRenderTarget> texture);

    /**
     * Rebuilds the transformed full-screen quad geometry for the requested frame size.
     */
    void InitTransformedVerts(float width, float height);

    /**
     * Binds frame-pass textures/shader variables and issues the full-screen frame draw.
     */
    void Render(int width, int height);

    /**
     * Added in our engine implementation: draws the first vertexCount vertices of a caller's sheet in this pass,
     * as a triangle list of pretransformed frame vertices.
     */
    void RenderList(int width, int height, ID3DVertexSheet* sheet, int vertexCount);

    void ResetTransientResources() noexcept;

  private:
    void BindPass(int width, int height);

  public:
    fa::string mName;
    ID3DVertexSheet* mVertexSheet = nullptr;
    float mWidth = 0.0f;
    float mHeight = 0.0f;
    std::shared_ptr<ID3DRenderTarget> mFrameTexture1;
    std::shared_ptr<ID3DRenderTarget> mFrameTexture2;
    std::shared_ptr<ID3DRenderTarget> mFrameTexture3;
    std::shared_ptr<ID3DRenderTarget> mFrameTexture4;
  };
} // namespace moho
