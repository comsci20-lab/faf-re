// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <memory>

namespace scfa::gal
{
  class VertexBuffer;
}

namespace moho
{
  class ID3DVertexStream
  {
  public:
    using BufferHandle = std::shared_ptr<scfa::gal::VertexBuffer>;

    ID3DVertexStream();

    virtual ~ID3DVertexStream();

    /**
     * boost::shared_ptr<scfa::gal::VertexBuffer> &
     *
     * Copies one vertex-buffer ownership lane into caller storage.
     */
    virtual BufferHandle& GetBuffer(BufferHandle& outBuffer) = 0;

    /**
     * int,int,bool,bool
     *
     * Locks one vertex-buffer byte range derived from stream element stride.
     */
    virtual void* Lock(int startVertex, int vertexCount, bool readOnly, bool discard) = 0;

    /**
     * Unlocks the active vertex-buffer lock lane when present.
     */
    virtual void Unlock() = 0;
  };
} // namespace moho
