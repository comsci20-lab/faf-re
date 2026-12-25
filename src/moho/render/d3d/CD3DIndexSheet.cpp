// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CD3DIndexSheet.h"

#include "scfa/core/utils/Global.h"
#include "scfa/gal/D3D9Utils.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/Error.hpp"
// The Direct3D 9 backend is Windows-only (the Linux client, issue #255).
#if SCFA_PLATFORM_WINDOWS
#include "scfa/gal/backends/d3d9/DeviceD3D9.hpp"
#endif
#include "moho/render/d3d/CD3DDevice.h"
#include <utility>

namespace moho
{
  namespace
  {
    constexpr std::uint32_t kIndexContextFormatToken16Bit = 1;
    constexpr std::uint32_t kIndexContextTypeStatic = 1;
    constexpr std::uint32_t kIndexContextTypeDynamic = 2;
    constexpr std::uint32_t kIndexElementSizeBytes = 2;
  } // namespace

  /**
   * Initializes list links and index-buffer context metadata, then optionally
   * creates the backing gal index buffer when a device is present.
   */
  CD3DIndexSheet::CD3DIndexSheet(
    CD3DDevice* const device,
    const std::uint32_t size,
    const bool dynamicUsage
  )
    : mLink()
    , mDevice(device)
    , mBuffer()
    , mContext()
  {
    mContext.format_ = kIndexContextFormatToken16Bit;
    mContext.size_ = size;
    mContext.type_ = dynamicUsage ? kIndexContextTypeDynamic : kIndexContextTypeStatic;

    if (mDevice != nullptr) {
      CreateBuffer();
    }
  }

  /**
   * Releases retained index-buffer ownership, destroys embedded context state,
   * and unlinks this node from its intrusive ring.
   */
  CD3DIndexSheet::~CD3DIndexSheet()
  {
    mBuffer.reset();
  }

  /**
   * Deletes this wrapper instance through the virtual destructor path.
   */
  void CD3DIndexSheet::Destroy()
  {
    delete this;
  }

  /**
   * Returns the owning D3D device wrapper lane.
   */
  CD3DDevice* CD3DIndexSheet::GetDevice()
  {
    return mDevice;
  }

  /**
   * Returns true when retained index-buffer context type equals static token `1`.
   */
  bool CD3DIndexSheet::IsStaticBufferType() const
  {
    return mBuffer.get()->GetContext()->type_ == kIndexContextTypeStatic;
  }

  /**
   * Returns true when retained index-buffer context type differs from token `1`.
   */
  bool CD3DIndexSheet::Func3()
  {
    return !IsStaticBufferType();
  }

  /**
   * boost::shared_ptr<scfa::gal::IndexBuffer> &
   *
   * Copies retained index-buffer ownership into caller storage.
   */
  CD3DIndexSheet::BufferHandle& CD3DIndexSheet::GetBuffer(
    BufferHandle& outBuffer
  )
  {
    outBuffer = mBuffer;
    return outBuffer;
  }

  /**
   * Returns retained index count from the backing buffer context.
   */
  std::uint32_t CD3DIndexSheet::GetSize() const
  {
    return mBuffer.get()->GetContext()->size_;
  }

  /**
   * Recreates the backing index buffer when the requested size differs.
   */
  bool CD3DIndexSheet::SetSize(
    const std::uint32_t size
  )
  {
    if (size == mBuffer.get()->GetContext()->size_) {
      return true;
    }

    DestroyBuffer();
    mContext.size_ = size;
    return CreateBuffer();
  }

  /**
   * std::uint32_t,std::uint32_t,bool,bool Locks one index range in units of 16-bit indices and returns mapped data. A
   * gal error is fatal: the handler (try over state 0) hands the error's file, line and text to `scfa::Die`.
   */
  std::int16_t* CD3DIndexSheet::Lock(
    const std::uint32_t startIndex,
    const std::uint32_t indexCount,
    const bool readOnly,
    const bool discard
  )
  {
    scfa::gal::IndexBuffer* const indexBuffer = mBuffer.get();
    if (indexBuffer == nullptr) {
      return nullptr;
    }

    std::uint32_t lockFlags = 0;
    if (readOnly) {
      lockFlags = std::to_underlying(scfa::gal::MohoD3DLockFlags::NoOverwrite);
    }
    if (discard) {
      lockFlags |= std::to_underlying(scfa::gal::MohoD3DLockFlags::Discard);
    }

    try {
      return indexBuffer->Lock(
        kIndexElementSizeBytes * startIndex,
        kIndexElementSizeBytes * indexCount,
        static_cast<scfa::gal::MohoD3DLockFlags>(lockFlags)
      );
    } catch (const scfa::gal::Error& error) {
      scfa::Die("%s(%d) %s", error.GetFile(), error.GetLine(), error.what());
    }
  }

  /**
   * Unlocks the retained index buffer when present.
   */
  void CD3DIndexSheet::Unlock()
  {
    if (scfa::gal::IndexBuffer* const indexBuffer = mBuffer.get(); indexBuffer != nullptr) {
      indexBuffer->Unlock();
    }
  }

  /**
   * Binds retained index-buffer ownership on the current D3D9 device lane.
   */
  void CD3DIndexSheet::SetBufferIndices()
  {
    scfa::gal::Device* const deviceD3D9 = mDevice->GetGalDevice();
    if (deviceD3D9 != nullptr) {
      deviceD3D9->SetBufferIndices(mBuffer);
    }
  }

  /**
   * Creates one gal index-buffer wrapper from retained context metadata. A gal error is fatal: the handler (try over
   * states 0..1) hands the error's file, line and text to `scfa::Die`.
   */
  bool CD3DIndexSheet::CreateBuffer()
  {
    if (mBuffer.get() == nullptr) {
      try {
        mBuffer = scfa::gal::IndexBuffer::Create(mContext);
      } catch (const scfa::gal::Error& error) {
        scfa::Die("%s(%d) %s", error.GetFile(), error.GetLine(), error.what());
      }
    }

    return true;
  }

  /**
   * Drops retained index-buffer ownership and clears handle state.
   */
  void CD3DIndexSheet::DestroyBuffer()
  {
    mBuffer.reset();
  }
} // namespace moho
