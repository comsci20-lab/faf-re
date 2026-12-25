// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/SimpleRenderWorldView.h"

#include <cstdint>

namespace
{
  std::uint32_t gSimpleRenderWorldViewOffsetInit = 0;
  moho::math::Vector3f gSimpleRenderWorldViewOffset{};
} // namespace

namespace moho
{
  /**
   * Installs this class's vtable, clears the shake toggle and stores the camera
   * payload the view reports from `GetCameraView`.
   */
  SimpleRenderWorldView::SimpleRenderWorldView(
    GeomCamera3* const cameraView
  )
    : mCanShake(false)
    , mCameraView(cameraView)
  {}

  void SimpleRenderWorldView::Render(
    CD3DPrimBatcher*,
    int,
    float,
    float
  )
  {}

  void SimpleRenderWorldView::RenderCommandGraph(
    CD3DPrimBatcher*,
    int,
    float,
    float
  )
  {}

  CameraImpl* SimpleRenderWorldView::GetCamera()
  {
    return nullptr;
  }

  GeomCamera3* SimpleRenderWorldView::GetCameraView()
  {
    return mCameraView;
  }

  moho::math::Vector3f* SimpleRenderWorldView::GetCameraOffset()
  {
    if ((gSimpleRenderWorldViewOffsetInit & 1u) == 0u) {
      gSimpleRenderWorldViewOffsetInit |= 1u;
      gSimpleRenderWorldViewOffset = moho::math::Vector3f::Zero();
    }
    return &gSimpleRenderWorldViewOffset;
  }

  float SimpleRenderWorldView::CameraGetTargetZoom()
  {
    return 0.0f;
  }

  float SimpleRenderWorldView::GetMaxZoom()
  {
    return 0.0f;
  }

  float SimpleRenderWorldView::CameraGetZoom()
  {
    return 0.0f;
  }

  void SimpleRenderWorldView::SetOrthographic(
    const bool enabled
  )
  {
    mCanShake = enabled;
  }

  bool SimpleRenderWorldView::CanShake()
  {
    return mCanShake;
  }
} // namespace moho
