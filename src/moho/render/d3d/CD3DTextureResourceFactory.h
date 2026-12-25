// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <memory>
#include "scfa/core/streams/MemBufferStream.h"
#include "moho/resource/ResourceFactory.h"

namespace moho
{
  class RD3DTextureResource;

  /**
   * Loads textures. Its prefetch step only maps the file; `LoadFromImpl` makes
   * the texture from those bytes on the loading thread.
   */
  class CD3DTextureResourceFactory : public ResourceFactoryPreload<RD3DTextureResource, scfa::MemBuffer<const char>>
  {
  public:
    CD3DTextureResourceFactory() = default;

    ~CD3DTextureResourceFactory() = default;

    /**
     * Maps the file and builds an `RD3DTextureResource` from it; nothing when
     * the path is empty, the file cannot be mapped, or the texture rejects it.
     */
    std::shared_ptr<RD3DTextureResource> LoadImpl(scfa::StrArg path) override;

    /**
     * Maps the file and hands back a shared copy of the mapping.
     */
    std::shared_ptr<scfa::MemBuffer<const char>> PreloadImpl(scfa::StrArg path) override;

    /**
     * Builds an `RD3DTextureResource` from bytes the prefetch step mapped.
     */
    std::shared_ptr<RD3DTextureResource>
    LoadFromImpl(scfa::StrArg path, std::shared_ptr<scfa::MemBuffer<const char>> prefetchData) override;
  };

  /**
   * Resolves `RD3DTextureResource` type metadata and registers the
   * `"d3d_textures"` prefetch lane.
   */
  void register_PrefetchType_d3d_textures();

  /**
   * The process-lifetime D3D texture factory; constructing it attaches it to
   * the resource manager.
   */
  extern CD3DTextureResourceFactory gTextureResourceFactory;
} // namespace moho
