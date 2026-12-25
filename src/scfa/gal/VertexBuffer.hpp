// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/utils/NonCopyable.h"
#include <memory>
#include "scfa/gal/D3D9Utils.h"

namespace scfa::gal
{
  class VertexBufferContext;

  /**
   * One vertex buffer as the engine sees it: its creation context and a
   * lock/unlock pair. `Device::CreateVertexBuffer` (slot 15) hands one out,
   * `Device::SetVertexBuffer` (slot 41) binds it. Both backends keep the
   * context.
   */
  class VertexBuffer : private scfa::NonCopyable
  {
  public:
    /**
     * Installs the abstract vertex-buffer vtable.
     */
    VertexBuffer();

    /**
     * Reinstalls the abstract vertex-buffer vtable.
     */
    virtual ~VertexBuffer() = 0;

    /**
     * Creates one vertex buffer on the active device.
     */
    static std::shared_ptr<VertexBuffer> Create(const VertexBufferContext& context);

    /**
     * Returns the context the buffer was created from.
     */
    virtual VertexBufferContext* GetContext() = 0;

    /**
     * Maps `size` bytes from byte `offset` (0/0 maps the whole buffer) and
     * returns the first mapped byte.
     */
    virtual void* Lock(unsigned int offset, unsigned int size, MohoD3DLockFlags lockFlags) = 0;

    /**
     * Releases the mapping `Lock` returned.
     */
    virtual void Unlock() = 0;
  };
} // namespace scfa::gal
