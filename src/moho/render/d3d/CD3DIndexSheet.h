// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/gal/IndexBufferContext.hpp"
#include "scfa/gal/IndexBuffer.hpp"
#include "moho/containers/TDatList.h"
#include "moho/render/ID3DIndexSheet.h"

namespace moho
{
  class CD3DDevice;

  class CD3DIndexSheet : public ID3DIndexSheet
  {
  public:
    using BufferHandle = ID3DIndexSheet::BufferHandle;

    /**
     * Initializes list links and index-buffer context metadata, then optionally
     * creates the backing gal index buffer when a device is present.
     */
    CD3DIndexSheet(CD3DDevice* device, std::uint32_t size, bool dynamicUsage);

    /**
     * Releases retained index-buffer ownership, destroys embedded context state,
     * and unlinks this node from its intrusive ring.
     */
    ~CD3DIndexSheet() override;

    /**
     * Deletes this wrapper instance through the virtual destructor path.
     */
    void Destroy() override;

    /**
     * Returns the owning D3D device wrapper lane.
     */
    CD3DDevice* GetDevice() override;

    /**
     * Returns true when retained index-buffer context type differs from token `1`.
     */
    bool Func3() override;

    /**
     * boost::shared_ptr<scfa::gal::IndexBuffer> &
     *
     * Copies retained index-buffer ownership into caller storage.
     */
    BufferHandle& GetBuffer(BufferHandle& outBuffer) override;

    /**
     * Returns retained index count from the backing buffer context.
     */
    std::uint32_t GetSize() const override;

    /**
     * Recreates the backing index buffer when the requested size differs.
     */
    bool SetSize(std::uint32_t size) override;

    /**
     * std::uint32_t,std::uint32_t,bool,bool
     *
     * Locks one index range in units of 16-bit indices and returns mapped data.
     */
    std::int16_t* Lock(std::uint32_t startIndex, std::uint32_t indexCount, bool readOnly, bool discard) override;

    /**
     * Unlocks the retained index buffer when present.
     */
    void Unlock() override;

    /**
     * Binds retained index-buffer ownership on the current D3D9 device lane.
     */
    void SetBufferIndices() override;

  private:
    /**
     * Returns true when retained index-buffer context type is the static token.
     */
    [[nodiscard]] bool IsStaticBufferType() const;

  public:
    /**
     * Creates the gal index buffer from the retained context when there is none (`IndexBuffer::Create`).
     * `CD3DDeviceResources:: InitResources` runs it for every sheet after a device reset.
     */
    bool CreateBuffer();

  private:
    /**
     * Drops retained index-buffer ownership and clears handle state.
     */
    void DestroyBuffer();

  public:
    TDatListItem<CD3DIndexSheet, void> mLink;
    CD3DDevice* mDevice;
    BufferHandle mBuffer;
    scfa::gal::IndexBufferContext mContext;
  };
} // namespace moho
