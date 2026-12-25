// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/gal/TextureContext.h"
#include "moho/containers/TDatList.h"
#include "moho/render/ID3DTextureSheet.h"
#include "moho/math/Vector2.h"
#include "moho/math/Vector3.h"

namespace moho
{
  class CD3DDevice;

  class CD3DDynamicTextureSheet : public ID3DTextureSheet
  {
  public:
    using TextureHandle = ID3DTextureSheet::TextureHandle;

    /**
     * CD3DDevice *,bool,std::uint32_t,std::uint32_t,std::uint32_t,bool Initializes intrusive-list linkage and texture
     * context metadata for one dynamic texture sheet instance.
     */
    explicit CD3DDynamicTextureSheet(
      CD3DDevice* device = nullptr,
      bool archiveTextureMode = false,
      std::uint32_t width = 0,
      std::uint32_t height = 0,
      std::uint32_t format = 0,
      bool dynamicUsage = false
    );

    /**
     * Releases retained texture/context ownership and unlinks this sheet from
     * its intrusive list.
     */
    ~CD3DDynamicTextureSheet() override;

    /**
     * Copies retained texture width/height into caller output.
     */
    moho::math::Vector3f* GetDimensions(moho::math::Vector3f* outDimensions) override;

    /**
     * Writes zeroed original-dimensions payload into caller output lane.
     */
    moho::math::Vector2i* GetOriginalDimensions(moho::math::Vector2i* outDimensions) override;

    /**
     * Returns retained texture byte-size metadata from wrapped texture context.
     */
    int GetTextureSizeInBytes() override;

    /**
     * boost::shared_ptr<scfa::gal::TextureD3D9> &
     *
     * Copies retained texture ownership into caller storage.
     */
    TextureHandle& GetTexture(TextureHandle& outTexture) override;

    /**
     * Locks the full texture level and returns mapped pitch + byte pointer.
     */
    bool Lock(std::uint32_t* outPitch, void** outBits) override;

    /**
     * Locks one caller-provided texture rectangle and returns pitch + byte pointer.
     */
    bool LockRect(const RECT* rect, std::uint32_t* outPitch, void** outBits) override;

    /**
     * Unlocks retained texture level 0.
     */
    bool Unlock() override;

    /**
     * Reads raw texture bytes from archive and recreates the wrapped texture.
     */
    bool ReadFromArchive(scfa::BinaryReader* reader) override;

    /**
     * Saves retained texture bytes to stream, with optional byte-count prefix.
     */
    bool SaveToArchive(scfa::Stream* stream, bool writeSizeHeader) override;

    /**
     * Recreates retained texture ownership from the current texture context;
     * a gal error is fatal (`scfa::Die`). Always returns true.
     */
    bool CreateTexture();

  public:
    TDatListItem<CD3DDynamicTextureSheet, void> mLink;
    CD3DDevice* mDevice;
    TextureHandle mTexture;
    scfa::gal::TextureContext mContext;
    bool mArchiveTextureMode;
  };
} // namespace moho
