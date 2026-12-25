// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/gal/RenderTargetContext.hpp"
#include "scfa/gal/RenderTarget.hpp"
#include "moho/containers/TDatList.h"
#include "moho/render/ID3DRenderTarget.h"

namespace moho
{
  class CD3DDevice;

  class CD3DRenderTarget : public ID3DRenderTarget
  {
  public:
    using SurfaceHandle = ID3DRenderTarget::SurfaceHandle;

    /**
     * Initializes intrusive-list links, clears owner lane, and seeds empty
     * render-target context/surface ownership state.
     */
    CD3DRenderTarget();

    /**
     * CD3DDevice *,boost::shared_ptr<scfa::gal::RenderTarget> Initializes intrusive-list links, stores owner lane, and
     * captures one incoming render-surface ownership handle.
     */
    CD3DRenderTarget(CD3DDevice* ownerDevice, SurfaceHandle surface);

    /**
     * Releases owned render-surface state, destroys embedded context lanes, and
     * unlinks this node from its intrusive ring.
     */
    ~CD3DRenderTarget() override;

    /**
     * Deletes this wrapper instance through the virtual destructor path.
     */
    void Destroy() override;

    /**
     * boost::shared_ptr<scfa::gal::RenderTarget> &
     *
     * Copies retained render-surface ownership into caller storage.
     */
    SurfaceHandle& GetSurface(SurfaceHandle& outSurface) override;

  private:
    /**
     * Releases retained render-target surface ownership and clears handle lanes.
     */
    void ReleaseSurfaceHandle();

  public:
    /**
     * Rebuilds render-target surface ownership from retained context lanes.
     */
    bool RecreateFromContext();

    /**
     * Clears current surface ownership, updates owner/context dimensions, and
     * rebuilds one render-target surface.
     */
    bool ConfigureAndRecreate(CD3DDevice* ownerDevice, int width, int height, int format);

  public:
    TDatListItem<CD3DRenderTarget, void> mLink;
    CD3DDevice* mOwnerDevice;
    scfa::gal::RenderTargetContext mRenderTargetContext;
    SurfaceHandle mSurface;
  };
} // namespace moho
