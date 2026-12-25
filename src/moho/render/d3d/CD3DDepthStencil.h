// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/gal/DepthStencilTargetContext.hpp"
#include "scfa/gal/DepthStencilTarget.hpp"
#include "moho/containers/TDatList.h"
#include "moho/render/ID3DDepthStencil.h"

namespace moho
{
  class CD3DDevice;

  class CD3DDepthStencil : public ID3DDepthStencil
  {
  public:
    using SurfaceHandle = ID3DDepthStencil::SurfaceHandle;

    /**
     * Initializes intrusive-list links, clears owner lane, and seeds empty
     * depth-stencil context/surface ownership state.
     */
    CD3DDepthStencil();

    /**
     * CD3DDevice *,boost::shared_ptr<scfa::gal::DepthStencilTarget> Initializes intrusive-list links, stores owner
     * lane, and captures one incoming depth-stencil surface ownership handle.
     */
    CD3DDepthStencil(CD3DDevice* ownerDevice, SurfaceHandle surface);

    /**
     * Releases owned depth-stencil surface state, destroys embedded context
     * lanes, and unlinks this node from its intrusive ring.
     */
    ~CD3DDepthStencil() override;

    /**
     * Deletes this wrapper instance through the virtual destructor path.
     */
    void Destroy() override;

    /**
     * boost::shared_ptr<scfa::gal::DepthStencilTarget> &
     *
     * Copies retained depth-stencil surface ownership into caller storage.
     */
    SurfaceHandle& GetSurface(SurfaceHandle& outSurface) override;

  private:
    /**
     * Releases retained depth-stencil surface ownership and clears handle lanes.
     */
    void ReleaseSurfaceHandle();

  public:
    /**
     * Rebuilds depth-stencil surface ownership from retained context lanes.
     */
    bool RecreateFromContext();

    /**
     * Clears current surface ownership, updates owner/context dimensions, and
     * rebuilds one depth-stencil surface.
     */
    bool ConfigureAndRecreate(CD3DDevice* ownerDevice, int width, int height, int format);

  public:
    TDatListItem<CD3DDepthStencil, void> mLink;
    CD3DDevice* mOwnerDevice;
    scfa::gal::DepthStencilTargetContext mDepthContext;
    SurfaceHandle mSurface;
  };
} // namespace moho
