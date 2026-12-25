// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CD3DDepthStencil.h"

namespace moho
{
  /**
   * Initializes intrusive-list links, clears owner lane, and seeds empty
   * depth-stencil context/surface ownership state.
   */
  CD3DDepthStencil::CD3DDepthStencil()
    : mLink()
    , mOwnerDevice(nullptr)
    , mDepthContext()
    , mSurface()
  {}

  /**
   * CD3DDevice *,boost::shared_ptr<scfa::gal::DepthStencilTarget> Initializes intrusive-list links, stores owner lane,
   * and captures one incoming depth-stencil surface ownership handle.
   */
  CD3DDepthStencil::CD3DDepthStencil(
    CD3DDevice* const ownerDevice,
    const SurfaceHandle surface
  )
    : mLink()
    , mOwnerDevice(ownerDevice)
    , mDepthContext()
    , mSurface(surface)
  {}

  /**
   * Releases owned depth-stencil surface state, destroys embedded context
   * lanes, and unlinks this node from its intrusive ring.
   */
  CD3DDepthStencil::~CD3DDepthStencil()
  {
    ReleaseSurfaceHandle();
  }

  /**
   * Deletes this wrapper instance through the virtual destructor path.
   */
  void CD3DDepthStencil::Destroy()
  {
    delete this;
  }

  /**
   * boost::shared_ptr<scfa::gal::DepthStencilTarget> &
   *
   * Copies retained depth-stencil surface ownership into caller storage.
   */
  CD3DDepthStencil::SurfaceHandle& CD3DDepthStencil::GetSurface(
    SurfaceHandle& outSurface
  )
  {
    outSurface = mSurface;
    return outSurface;
  }

  /**
   * Releases retained depth-stencil surface ownership and clears handle lanes.
   */
  void CD3DDepthStencil::ReleaseSurfaceHandle()
  {
    mSurface.reset();
  }

  /**
   * Recreates the surface from the retained context through
   * `scfa::gal::DepthStencilTarget::Create`.
   */
  bool CD3DDepthStencil::RecreateFromContext()
  {
    mSurface = scfa::gal::DepthStencilTarget::Create(mDepthContext);
    return true;
  }

  bool CD3DDepthStencil::ConfigureAndRecreate(
    CD3DDevice* const ownerDevice,
    const int width,
    const int height,
    const int format
  )
  {
    ReleaseSurfaceHandle();
    mOwnerDevice = ownerDevice;
    mDepthContext.width_ = static_cast<std::uint32_t>(width);
    mDepthContext.height_ = static_cast<std::uint32_t>(height);
    mDepthContext.format_ = static_cast<std::uint32_t>(format);
    return RecreateFromContext();
  }
} // namespace moho
