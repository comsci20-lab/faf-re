// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CD3DRenderTarget.h"

#include "scfa/core/utils/Global.h"
#include "scfa/gal/Error.hpp"

namespace moho
{
  /**
   * Initializes intrusive-list links, clears owner lane, and seeds empty
   * render-target context/surface ownership state.
   */
  CD3DRenderTarget::CD3DRenderTarget()
    : mLink()
    , mOwnerDevice(nullptr)
    , mRenderTargetContext()
    , mSurface()
  {}

  /**
   * CD3DDevice *,boost::shared_ptr<scfa::gal::RenderTarget> Initializes intrusive-list links, stores owner lane, and
   * captures one incoming render-surface ownership handle.
   */
  CD3DRenderTarget::CD3DRenderTarget(
    CD3DDevice* const ownerDevice,
    const SurfaceHandle surface
  )
    : mLink()
    , mOwnerDevice(ownerDevice)
    , mRenderTargetContext()
    , mSurface(surface)
  {}

  /**
   * Releases owned render-surface state, destroys embedded context lanes, and
   * unlinks this node from its intrusive ring.
   */
  CD3DRenderTarget::~CD3DRenderTarget()
  {
    ReleaseSurfaceHandle();
  }

  /**
   * Deletes this wrapper instance through the virtual destructor path.
   */
  void CD3DRenderTarget::Destroy()
  {
    delete this;
  }

  /**
   * boost::shared_ptr<scfa::gal::RenderTarget> &
   *
   * Copies retained render-surface ownership into caller storage.
   */
  CD3DRenderTarget::SurfaceHandle& CD3DRenderTarget::GetSurface(
    SurfaceHandle& outSurface
  )
  {
    outSurface = mSurface;
    return outSurface;
  }

  /**
   * Releases retained render-target surface ownership and clears handle lanes.
   */
  void CD3DRenderTarget::ReleaseSurfaceHandle()
  {
    mSurface.reset();
  }

  /**
   * Recreates the surface from the retained context through `scfa::gal::RenderTarget::Create`. A device error is fatal:
   * the handler hands the error's file, line and text to `scfa::Die`.
   */
  bool CD3DRenderTarget::RecreateFromContext()
  {
    try {
      mSurface = scfa::gal::RenderTarget::Create(mRenderTargetContext);
    } catch (const scfa::gal::Error& error) {
      scfa::Die("%s(%d) %s", error.GetFile(), error.GetLine(), error.what());
    }
    return true;
  }

  bool CD3DRenderTarget::ConfigureAndRecreate(
    CD3DDevice* const ownerDevice,
    const int width,
    const int height,
    const int format
  )
  {
    ReleaseSurfaceHandle();
    mOwnerDevice = ownerDevice;
    mRenderTargetContext.width_ = static_cast<std::uint32_t>(width);
    mRenderTargetContext.height_ = static_cast<std::uint32_t>(height);
    mRenderTargetContext.format_ = static_cast<std::uint32_t>(format);
    return RecreateFromContext();
  }
} // namespace moho
