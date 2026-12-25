// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CD3DVertexStream.h"

#include "scfa/core/utils/Global.h"
#include "scfa/gal/D3D9Utils.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/Error.hpp"
#include <utility>
// The Direct3D 9 backend is Windows-only (the Linux client, issue #255).
#if SCFA_PLATFORM_WINDOWS
#include "scfa/gal/backends/d3d9/DeviceD3D9.hpp"
#endif

namespace moho
{
  namespace
  {
    constexpr std::uint32_t kVertexContextTypeDefault = 1;
    constexpr std::uint32_t kVertexContextUsageStatic = 1;
    constexpr std::uint32_t kVertexContextUsageDynamic = 2;
  } // namespace

  /**
   * Initializes vertex-buffer context metadata and clears retained buffer
   * ownership state.
   */
  CD3DVertexStream::CD3DVertexStream(
    CD3DDevice* const device,
    const std::uint32_t width,
    const std::uint32_t strideBytes,
    const bool dynamicUsage
  )
    : mDevice(device)
    , mContext()
    , mBuffer()
  {
    mContext.type_ = kVertexContextTypeDefault;
    mContext.usage_ = dynamicUsage ? kVertexContextUsageDynamic : kVertexContextUsageStatic;
    mContext.vertexCount_ = width;
    mContext.stride_ = strideBytes;
  }

  /**
   * Releases retained vertex-buffer ownership and destroys embedded context state.
   */
  CD3DVertexStream::~CD3DVertexStream()
  {
    ReleaseBufferHandle();
  }

  /**
   * boost::shared_ptr<scfa::gal::VertexBuffer> &
   *
   * Copies retained vertex-buffer ownership into caller storage.
   */
  CD3DVertexStream::BufferHandle& CD3DVertexStream::GetBuffer(
    BufferHandle& outBuffer
  )
  {
    outBuffer = mBuffer;
    return outBuffer;
  }

  /**
   * int,int,bool,bool Locks one vertex range using context stride and returns mapped data. Only the buffer lock is
   * guarded: a gal error from it is fatal, the handler (try over state 0) hands the error's file.
   */
  void* CD3DVertexStream::Lock(
    const int startVertex,
    const int vertexCount,
    const bool readOnly,
    const bool discard
  )
  {
    const std::uint32_t strideBytes = mBuffer.get()->GetContext()->stride_;

    std::uint32_t lockFlags = 0;
    if (readOnly) {
      lockFlags = std::to_underlying(scfa::gal::MohoD3DLockFlags::NoOverwrite);
    }
    if (discard) {
      lockFlags |= std::to_underlying(scfa::gal::MohoD3DLockFlags::Discard);
    }

    const int byteOffset = startVertex * static_cast<int>(strideBytes);
    const int byteSize = vertexCount * static_cast<int>(strideBytes);

    try {
      return mBuffer.get()->Lock(
        static_cast<std::uint32_t>(byteOffset),
        static_cast<std::uint32_t>(byteSize),
        static_cast<scfa::gal::MohoD3DLockFlags>(lockFlags)
      );
    } catch (const scfa::gal::Error& error) {
      scfa::Die("%s(%d) %s", error.GetFile(), error.GetLine(), error.what());
    }
  }

  /**
   * Unlocks the retained vertex buffer when present.
   */
  void CD3DVertexStream::Unlock()
  {
    if (scfa::gal::VertexBuffer* const vertexBuffer = mBuffer.get(); vertexBuffer != nullptr) {
      vertexBuffer->Unlock();
    }
  }

  /**
   * Releases retained vertex-buffer ownership and clears handle lanes. `BufferHandle` is
   * `boost::shared_ptr<scfa::gal::VertexBuffer>` (`ID3DVertexStream::BufferHandle`).
   */
  void CD3DVertexStream::ReleaseBufferHandle()
  {
    mBuffer.reset();
  }

  /**
   * Creates one gal vertex-buffer wrapper from retained context metadata. A gal error is fatal: the handler (try over
   * states 0..1) hands the error's file, line and text to `scfa::Die`.
   */
  bool CD3DVertexStream::CreateBuffer()
  {
    if (mBuffer.get() == nullptr) {
      if (mContext.vertexCount_ == 0) {
        return false;
      }

      try {
        mBuffer = scfa::gal::VertexBuffer::Create(mContext);
      } catch (const scfa::gal::Error& error) {
        scfa::Die("%s(%d) %s", error.GetFile(), error.GetLine(), error.what());
      }
    }

    return true;
  }
} // namespace moho
