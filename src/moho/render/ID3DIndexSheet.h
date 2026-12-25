// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include <memory>

namespace scfa::gal
{
  class IndexBuffer;
}

namespace moho
{
  class CD3DDevice;

  class ID3DIndexSheet
  {
  public:
    using BufferHandle = std::shared_ptr<scfa::gal::IndexBuffer>;

    ID3DIndexSheet();

    virtual ~ID3DIndexSheet();

    /**
     * Deletes this wrapper through the virtual destructor path.
     */
    virtual void Destroy() = 0;

    /**
     * Returns the owning D3D device wrapper lane.
     */
    virtual CD3DDevice* GetDevice() = 0;

    /**
     * Returns whether the retained index-buffer lane is in non-default mode.
     */
    virtual bool Func3() = 0;

    /**
     * boost::shared_ptr<scfa::gal::IndexBuffer> &
     *
     * Copies one index-buffer ownership lane into caller storage.
     */
    virtual BufferHandle& GetBuffer(BufferHandle& outBuffer) = 0;

    /**
     * Returns the retained index count.
     */
    virtual std::uint32_t GetSize() const = 0;

    /**
     * Updates retained index count and recreates backing buffer as needed.
     */
    virtual bool SetSize(std::uint32_t size) = 0;

    /**
     * std::uint32_t,std::uint32_t,bool,bool
     *
     * Locks one index-buffer byte range derived from index stride.
     */
    virtual std::int16_t* Lock(std::uint32_t startIndex, std::uint32_t indexCount, bool readOnly, bool discard) = 0;

    /**
     * Unlocks the active index-buffer lock lane when present.
     */
    virtual void Unlock() = 0;

    /**
     * Binds the retained index buffer on the active gal device.
     */
    virtual void SetBufferIndices() = 0;
  };
} // namespace moho
