// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <d3d10.h>

#include "scfa/core/streams/MemBufferStream.h"
#include "scfa/gal/Texture.hpp"
#include "scfa/gal/TextureContext.h"
#include "platform/Platform.h"

namespace scfa::gal
{
  class TextureD3D10 : public Texture
  {
  public:
    /**
     * Initializes vtable/context lanes and clears retained texture lock/state members.
     */
    TextureD3D10();

    /**
     * Initializes one D3D10 texture wrapper from caller context + retained texture/SRV
     * handles, then rebuilds mip/format-dependent lock state.
     */
    TextureD3D10(const TextureContext* context, ID3D10Texture2D* texture, ID3D10ShaderResourceView* shaderResourceView);

    ~TextureD3D10() override;

    /**
     * Returns the embedded texture-context lane.
     */
    TextureContext* GetContext() override;

    /**
     * Maps one texture level (the rect is ignored - D3D10 maps whole
     * levels), records the mapping in `lockHistory_[level]` and returns it.
     */
    TextureLockRect Lock(int level, const RECT& rect, int flags) override;

    /**
     * Releases one mapping: `Unlock(lock.level)` through the vtable.
     */
    int Unlock(TextureLockRect lock) override;

    /**
     * Unmaps one texture level and clears lock-tracking state lanes.
     */
    int Unlock(int level) override;

    /**
     * Serializes texture bytes into the caller-provided memory buffer.
     */
    void SaveToBuffer(scfa::MemBuffer<char>* outBuffer) override;

    /**
     * Validates and returns the retained shader-resource-view lane.
     */
    ID3D10ShaderResourceView* GetShaderResourceViewOrThrow();

    /**
     * Validates and returns the retained texture lane.
     */
    ID3D10Texture2D* GetTextureOrThrow();

    /**
     * Releases retained texture/state resources and resets texture context lanes.
     */
    void DestroyState();

    /**
     * Rebuilds texture wrapper state from caller context + texture/SRV handles and
     * allocates per-level lock-history storage.
     */
    void InitializeState(
      const TextureContext* context,
      ID3D10Texture2D* texture,
      ID3D10ShaderResourceView* shaderResourceView
    );

  public:
    TextureContext context_{};
    ID3D10Texture2D* texture_ = nullptr;
    ID3D10Texture2D* stagingTexture_ = nullptr;
    ID3D10ShaderResourceView* shaderResourceView_ = nullptr;
    bool lockActive_ = false;
    int lockLevel_ = 0;
    TextureLockRect* lockHistory_ = nullptr;
    int contextFormatBackup_ = 0;
  };
} // namespace scfa::gal
