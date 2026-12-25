// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CD3DDynamicTextureSheet.h"

#include "scfa/core/streams/BinaryReader.h"
#include "scfa/core/streams/Stream.h"
#include "scfa/core/utils/Global.h"
#include "scfa/gal/D3D9Utils.h"
#include "scfa/gal/Error.hpp"
// The Direct3D 9 backend is Windows-only (the Linux client, issue #255).
#if SCFA_PLATFORM_WINDOWS
#include "scfa/gal/backends/d3d9/DeviceD3D9.hpp"
#include "scfa/gal/backends/d3d9/TextureD3D9.hpp"
#endif
#include "moho/render/d3d/CD3DDevice.h"

namespace moho
{
  namespace
  {
    constexpr std::uint32_t kTextureSourceArchive = 1u;
    constexpr std::uint32_t kTextureSourceDevice = 2u;
    constexpr std::uint32_t kTextureUsageStatic = 1u;
    constexpr std::uint32_t kTextureUsageDynamic = 2u;
    constexpr std::uint32_t kDefaultMipmapLevels = 1u;
  } // namespace

  /**
   * CD3DDevice *,bool,std::uint32_t,std::uint32_t,std::uint32_t,bool Initializes list links, binds optional
   * owner-device lane, and seeds texture context fields used by the archive/device texture creation path.
   */
  CD3DDynamicTextureSheet::CD3DDynamicTextureSheet(
    CD3DDevice* const device,
    const bool archiveTextureMode,
    const std::uint32_t width,
    const std::uint32_t height,
    const std::uint32_t format,
    const bool dynamicUsage
  )
    : mLink()
    , mDevice(device)
    , mTexture()
    , mContext()
    , mArchiveTextureMode(archiveTextureMode)
  {
    mContext.source_ = kTextureSourceDevice;
    mContext.width_ = width;
    mContext.height_ = height;
    mContext.format_ = format;
    mContext.mipmapLevels_ = archiveTextureMode ? 0u : kDefaultMipmapLevels;
    mContext.usage_ = dynamicUsage ? kTextureUsageDynamic : kTextureUsageStatic;
  }

  /**
   * Releases retained texture/context ownership and unlinks this sheet from
   * its intrusive list.
   */
  CD3DDynamicTextureSheet::~CD3DDynamicTextureSheet()
  {
    mTexture.reset();
  }

  /**
   * Copies retained texture width/height into caller output.
   */
  moho::math::Vector3f* CD3DDynamicTextureSheet::GetDimensions(
    moho::math::Vector3f* const outDimensions
  )
  {
    if (outDimensions == nullptr) {
      return nullptr;
    }

    const scfa::gal::TextureContext* context = &mContext;
    if (auto* const texture = mTexture.get(); texture != nullptr) {
      context = texture->GetContext();
    }

    outDimensions->x = static_cast<float>(context->width_);
    outDimensions->y = static_cast<float>(context->height_);
    outDimensions->z = 0.0f;
    return outDimensions;
  }

  /**
   * Writes zeroed original-dimensions payload into caller output lane.
   */
  moho::math::Vector2i* CD3DDynamicTextureSheet::GetOriginalDimensions(
    moho::math::Vector2i* const outDimensions
  )
  {
    if (outDimensions == nullptr) {
      return nullptr;
    }

    outDimensions->x = 0;
    outDimensions->y = 0;
    return outDimensions;
  }

  /**
   * Returns retained texture byte-size metadata from wrapped texture context.
   */
  int CD3DDynamicTextureSheet::GetTextureSizeInBytes()
  {
    if (auto* const texture = mTexture.get(); texture != nullptr) {
      return static_cast<int>(texture->GetContext()->reserved0x50_);
    }
    return 0;
  }

  /**
   * boost::shared_ptr<scfa::gal::TextureD3D9> &
   *
   * Copies retained texture ownership into caller storage.
   */
  CD3DDynamicTextureSheet::TextureHandle& CD3DDynamicTextureSheet::GetTexture(
    TextureHandle& outTexture
  )
  {
    outTexture = mTexture;
    return outTexture;
  }

  /**
   * Locks the full texture level and returns mapped pitch + byte pointer.
   */
  bool CD3DDynamicTextureSheet::Lock(
    std::uint32_t* const outPitch,
    void** const outBits
  )
  {
    if (outPitch == nullptr || outBits == nullptr || mTexture.get() == nullptr) {
      return false;
    }

    const RECT fullRect{};

    auto* const context = mTexture->GetContext();
    const auto lockFlags = static_cast<int>(
      context->usage_ == kTextureUsageDynamic ? scfa::gal::MohoD3DLockFlags::Discard : scfa::gal::MohoD3DLockFlags::None
    );

    const scfa::gal::TextureLockRect lockRect = mTexture->Lock(0, fullRect, lockFlags);
    *outPitch = static_cast<std::uint32_t>(lockRect.pitch);
    *outBits = lockRect.bits;

    return true;
  }

  /**
   * Locks one caller-provided texture rectangle and returns pitch + byte pointer.
   */
  bool CD3DDynamicTextureSheet::LockRect(
    const RECT* const rect,
    std::uint32_t* const outPitch,
    void** const outBits
  )
  {
    if (rect == nullptr || outPitch == nullptr || outBits == nullptr || mTexture.get() == nullptr) {
      return false;
    }

    const scfa::gal::TextureLockRect lockRect = mTexture->Lock(0, *rect, 0);
    *outPitch = static_cast<std::uint32_t>(lockRect.pitch);
    *outBits = lockRect.bits;
    return true;
  }

  /**
   * Unlocks retained texture level 0. A gal error is fatal: the handler (try
   * over state 0) hands the error's file, line and text to `scfa::Die`.
   */
  bool CD3DDynamicTextureSheet::Unlock()
  {
    if (mTexture.get() == nullptr) {
      return false;
    }
    try {
      mTexture->Unlock(0);
    } catch (const scfa::gal::Error& error) {
      scfa::Die("%s(%d) %s", error.GetFile(), error.GetLine(), error.what());
    }
    return true;
  }

  /**
   * Reads raw texture bytes from archive and recreates the wrapped texture.
   */
  bool CD3DDynamicTextureSheet::ReadFromArchive(
    scfa::BinaryReader* const reader
  )
  {
    if (reader == nullptr) {
      return false;
    }

    std::uint32_t byteCount = 0;
    reader->Read(&byteCount, sizeof(byteCount));

    scfa::MemBuffer<char> textureBytes = scfa::AllocMemBuffer(byteCount);
    if (byteCount != 0) {
      reader->Read(textureBytes.data(), byteCount);
    }

    mContext.SetDataBuffer(textureBytes);
    mContext.source_ = kTextureSourceArchive;
    return CreateTexture();
  }

  /**
   * Saves retained texture bytes to stream, with optional byte-count prefix. A gal error while reading the texture back
   * is fatal: the handler (try over state 1) hands the error's file, line and text to `scfa::Die`.
   */
  bool CD3DDynamicTextureSheet::SaveToArchive(
    scfa::Stream* const stream,
    const bool writeSizeHeader
  )
  {
    if (stream == nullptr || mTexture.get() == nullptr) {
      return false;
    }

    scfa::MemBuffer<char> textureBytes{};
    try {
      mTexture->SaveToBuffer(&textureBytes);
    } catch (const scfa::gal::Error& error) {
      scfa::Die("%s(%d) %s", error.GetFile(), error.GetLine(), error.what());
    }

    const std::uint32_t byteCount = static_cast<std::uint32_t>(textureBytes.Size());
    if (writeSizeHeader) {
      stream->Write(byteCount);
    }

    if (byteCount != 0) {
      stream->Write(textureBytes.data(), byteCount);
    }

    return true;
  }

  /**
   * Recreates retained texture ownership from the current texture context through `scfa::gal::Texture::Create`. A gal
   * error is fatal: the handler (try over states 0..1) hands the error's file, line and text to `scfa::Die`.
   */
  bool CD3DDynamicTextureSheet::CreateTexture()
  {
    try {
      mTexture = scfa::gal::Texture::Create(mContext);
    } catch (const scfa::gal::Error& error) {
      scfa::Die("%s(%d) %s", error.GetFile(), error.GetLine(), error.what());
    }
    return true;
  }
} // namespace moho
