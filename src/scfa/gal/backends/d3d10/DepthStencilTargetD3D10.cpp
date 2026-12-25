// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/gal/backends/d3d10/D3D10Private.h"

namespace scfa::gal
{
  namespace
  {

    /**
     * Executes the non-deleting destructor body lanes for
     * `DepthStencilTargetD3D10`.
     */
    void DestroyDepthStencilTargetD3D10Body(
      DepthStencilTargetD3D10* const depthStencilTarget
    )
    {
      depthStencilTarget->DestroyState();
    }
  } // namespace

  /**
   * Initializes one D3D10 depth-stencil target object to default context
   * values and null retained texture/view lanes.
   */
  [[nodiscard]] DepthStencilTargetD3D10* InitializeDepthStencilTargetD3D10DefaultState(
    DepthStencilTargetD3D10* const target
  )
  {
    target->context_ = DepthStencilTargetContext{};
    target->depthStencilTexture_ = nullptr;
    target->depthStencilView_ = nullptr;
    target->shaderResourceView_ = nullptr;
    return target;
  }

  /**
   * Initializes one D3D10 depth-stencil wrapper from context + texture/DSV/SRV lanes.
   */
  DepthStencilTargetD3D10::DepthStencilTargetD3D10(
    const DepthStencilTargetContext* const context,
    ID3D10Texture2D* const depthStencilTexture,
    ID3D10DepthStencilView* const depthStencilView,
    ID3D10ShaderResourceView* const shaderResourceView
  )
    : context_()
    , depthStencilTexture_(nullptr)
    , depthStencilView_(nullptr)
    , shaderResourceView_(nullptr)
  {
    (void)InitializeDepthStencilTargetD3D10DefaultState(this);
    DestroyState();
    context_.width_ = context->width_;
    context_.height_ = context->height_;
    context_.format_ = context->format_;
    context_.field0x10_ = context->field0x10_;
    depthStencilTexture_ = depthStencilTexture;
    depthStencilView_ = depthStencilView;
    shaderResourceView_ = shaderResourceView;
  }

  DepthStencilTargetD3D10::~DepthStencilTargetD3D10()
  {
    DestroyDepthStencilTargetD3D10Body(this);
  }

  /**
   * Returns the embedded depth-stencil context lane.
   */
  DepthStencilTargetContext* DepthStencilTargetD3D10::GetContext()
  {
    return &context_;
  }

  /**
   * Releases retained depth-stencil texture/view pointers and resets context lanes.
   */
  void DepthStencilTargetD3D10::DestroyState()
  {
    SafeRelease(depthStencilTexture_);
    SafeRelease(depthStencilView_);

    const DepthStencilTargetContext resetContext{};
    context_.width_ = resetContext.width_;
    context_.height_ = resetContext.height_;
    context_.format_ = resetContext.format_;
    context_.field0x10_ = resetContext.field0x10_;
  }

  /**
   * Validates and returns the retained depth-stencil-view lane.
   */
  ID3D10DepthStencilView* DepthStencilTargetD3D10::GetDepthStencilViewOrThrow()
  {
    if (depthStencilView_ == nullptr) {
      ThrowGalError("DepthStencilTargetD3D10.cpp", 76, "depth stencil view not valid");
    }

    return depthStencilView_;
  }

  /**
   * Validates and returns the retained shader-resource-view lane.
   */
  ID3D10ShaderResourceView* DepthStencilTargetD3D10::GetShaderResourceViewOrThrow()
  {
    if (shaderResourceView_ == nullptr) {
      ThrowGalError("DepthStencilTargetD3D10.cpp", 82, "shader resource view not valid");
    }

    return shaderResourceView_;
  }
} // namespace scfa::gal
