// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "MeshThumbnail.h"

#include <new>

namespace moho
{
  /**
   * Initializes one empty thumbnail request with default camera state, identity-forward orientation lane, magenta tint
   * sentinel, and normalized output rectangle `[0,0,1,1]`.
   */
  MeshThumbnail::MeshThumbnail()
    : requestId(0)
    , camera()
    , meshInstance(nullptr)
    , orientation()
    , color(0xFFFF00FFu)
    , outputRect{}
    , outputSheet()
  {
    orientation.w = 1.0f;
    orientation.x = 0.0f;
    orientation.y = 0.0f;
    orientation.z = 0.0f;
    outputRect.x0 = 0.0f;
    outputRect.z0 = 0.0f;
    outputRect.x1 = 1.0f;
    outputRect.z1 = 1.0f;
  }

  /**
   * Deep-copies the embedded camera payload and value-copy lanes, then
   * bumps shared ownership on the output-sheet smart pointer lane.
   */
  MeshThumbnail::MeshThumbnail(
    const MeshThumbnail& rhs
  )
    : requestId(rhs.requestId)
    , camera(rhs.camera)
    , meshInstance(rhs.meshInstance)
    , orientation(rhs.orientation)
    , color(rhs.color)
    , outputRect(rhs.outputRect)
    , outputSheet(rhs.outputSheet)
  {}

  /**
   * Member-wise copy assignment in declaration order. No self-assignment test (every member assignment is self-safe),
   * and the vptr and the padding gaps are left alone.
   */
  MeshThumbnail& MeshThumbnail::operator=(
    const MeshThumbnail& rhs
  )
  {
    requestId = rhs.requestId;
    camera = rhs.camera;
    meshInstance = rhs.meshInstance;
    orientation = rhs.orientation;
    color = rhs.color;
    outputRect = rhs.outputRect;
    outputSheet = rhs.outputSheet;
    return *this;
  }

  /**
   * Initializes one thumbnail request payload with camera/mesh/output metadata.
   */
  MeshThumbnail::MeshThumbnail(
    const GeomCamera3& cameraArg,
    const std::uint32_t requestIdArg,
    MeshInstance* const meshInstanceArg,
    const moho::math::Quaternionf& orientationArg,
    const std::uint32_t colorArg,
    const scfa::Rect2f& outputRectArg,
    const std::shared_ptr<ID3DTextureSheet>& outputSheetArg
  )
    : requestId(requestIdArg)
    , camera(cameraArg)
    , meshInstance(meshInstanceArg)
    , orientation(orientationArg)
    , color(colorArg)
    , outputRect(outputRectArg)
    , outputSheet(outputSheetArg)
  {}

  /**
   * Releases output-sheet ownership and destroys embedded camera payload.
   */
  MeshThumbnail::~MeshThumbnail()
  {
    outputSheet.reset();
  }
} // namespace moho
