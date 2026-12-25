// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "moho/render/BoxRenderer.h"
#include "moho/render/CRenFrame.h"

namespace moho
{
  class CWldSession;
  struct GeomCamera3;

  class BoundaryRenderer
  {
  public:
    /**
     * Initializes the boundary renderer body resources and frame-pass state.
     */
    BoundaryRenderer();

    /**
     * Tears down boundary frame-pass state and body geometry resources.
     */
    virtual ~BoundaryRenderer();

    /**
     * Rebuilds boundary box geometry resources for the provided body subobject.
     */
    static void Init(BoxRenderer* boundaryRendererBody);

    void Init();

  public:
    BoxRenderer mBoundaryRendererBody;
    CRenFrame mFrame;
  };

  /**
   * Draws the playable-area boundary wall for one head. Skips entirely when the playable rect already matches the
   * terrain's own world bounds; otherwise clears the stencil.
   */
  void RenderPlayableBoundary(
    unsigned int headIndex,
    BoundaryRenderer& boundary,
    CWldSession& session,
    const GeomCamera3& camera
  );
} // namespace moho
