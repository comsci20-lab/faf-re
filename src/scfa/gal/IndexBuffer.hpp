// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "scfa/core/utils/NonCopyable.h"
#include <memory>
#include "scfa/gal/D3D9Utils.h"

namespace scfa::gal
{
  class IndexBufferContext;

  /**
   * One index buffer: its creation context and a lock/unlock pair.
   * `Device::CreateIndexBuffer` (slot 16) hands one out,
   * `Device::SetBufferIndices` (slot 42) binds it. Both backends keep the
   * context.
   */
  class IndexBuffer : private scfa::NonCopyable
  {
  public:
    /**
     * Installs the abstract index-buffer vtable.
     */
    IndexBuffer();

    /**
     * Reinstalls the abstract index-buffer vtable.
     */
    virtual ~IndexBuffer() = 0;

    /**
     * Creates one index buffer on the active device.
     */
    static std::shared_ptr<IndexBuffer> Create(const IndexBufferContext& context);

    /**
     * Returns the context the buffer was created from.
     */
    virtual IndexBufferContext* GetContext() = 0;

    /**
     * Maps `size` bytes from byte `offset` (0/0 maps the whole buffer) and
     * returns the first mapped index.
     */
    virtual std::int16_t* Lock(unsigned int offset, unsigned int size, MohoD3DLockFlags lockFlags) = 0;

    /**
     * Releases the mapping `Lock` returned.
     */
    virtual void Unlock() = 0;
  };
} // namespace scfa::gal
