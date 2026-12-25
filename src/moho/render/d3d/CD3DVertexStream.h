// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/gal/VertexBufferContext.hpp"
#include "scfa/gal/VertexBuffer.hpp"
#include "moho/render/ID3DVertexStream.h"

namespace moho
{
  class CD3DDevice;

  class CD3DVertexStream : public ID3DVertexStream
  {
  public:
    using BufferHandle = ID3DVertexStream::BufferHandle;

    /**
     * Initializes vertex-buffer context metadata and clears retained buffer
     * ownership state.
     */
    CD3DVertexStream(CD3DDevice* device, std::uint32_t width, std::uint32_t strideBytes, bool dynamicUsage);

    /**
     * Releases retained vertex-buffer ownership and destroys embedded context state.
     */
    ~CD3DVertexStream() override;

    /**
     * boost::shared_ptr<scfa::gal::VertexBuffer> &
     *
     * Copies retained vertex-buffer ownership into caller storage.
     */
    BufferHandle& GetBuffer(BufferHandle& outBuffer) override;

    /**
     * int,int,bool,bool
     *
     * Locks one vertex range using context stride and returns mapped data.
     */
    void* Lock(int startVertex, int vertexCount, bool readOnly, bool discard) override;

    /**
     * Unlocks the retained vertex buffer when present.
     */
    void Unlock() override;

  private:
    /**
     * Releases retained vertex-buffer ownership and clears handle lanes.
     */
    void ReleaseBufferHandle();

  public:
    /**
     * Creates one gal vertex-buffer wrapper from retained context metadata.
     */
    bool CreateBuffer();

  public:
    CD3DDevice* mDevice;
    scfa::gal::VertexBufferContext mContext;
    BufferHandle mBuffer;
  };
} // namespace moho
