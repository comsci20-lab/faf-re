// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/utils/NonCopyable.h"
#include <memory>
#include "scfa/core/streams/MemBufferStream.h"
#include "platform/Platform.h"

namespace scfa::gal
{
  class TextureContext;

  /**
   * One mapped mip level: what `Texture::Lock` hands back and
   * `Texture::Unlock(TextureLockRect)` takes to release it. `flags` are the gal
   * lock flags the caller asked for (on D3D9 bit 0 becomes `D3DLOCK_DISCARD`,
   * bit 1 `D3DLOCK_READONLY`); `pitch` and `bits` are the mapped row pitch and
   * first texel. Both backends fill it in field order.
   */
  struct TextureLockRect
  {
    int flags = 0;
    int level = 0;
    int pitch = 0;
    void* bits = nullptr;
  };

  /**
   * The backend-neutral texture. `TextureD3D9` and `TextureD3D10` implement it;
   * everything above the backends holds one as `boost::shared_ptr<Texture>`.
   */
  class Texture : private scfa::NonCopyable
  {
  public:
    /**
     * Installs the abstract texture vtable.
     */
    Texture();

    virtual ~Texture() = 0;

    /**
     * Creates one texture on `Device::GetInstance()`.
     */
    static std::shared_ptr<Texture> Create(const TextureContext& context);

    /**
     * Returns the descriptor the texture was built from.
     */
    virtual TextureContext* GetContext() = 0;

    /**
     * Maps mip `level` (the whole level when `rect` is empty) and returns
     * the mapping. The rect is always read, never null-tested.
     */
    virtual TextureLockRect Lock(int level, const RECT& rect, int flags) = 0;

    /**
     * Releases the mapping `Lock` returned: forwards `lock.level` to slot 3 (`ret 0x10` - the rect arrives by value).
     * Slots 3 and 4 are one overloaded name; MSVC lays overloaded virtuals out in reverse declaration order.
     */
    virtual int Unlock(TextureLockRect lock) = 0;

    /**
     * Unmaps mip `level`.
     */
    virtual int Unlock(int level) = 0;

    /**
     * Serializes the texture into `outBuffer`.
     */
    virtual void SaveToBuffer(scfa::MemBuffer<char>* outBuffer) = 0;
  };
} // namespace scfa::gal
