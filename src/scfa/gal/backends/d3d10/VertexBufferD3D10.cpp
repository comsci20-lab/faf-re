// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/gal/backends/d3d10/D3D10Private.h"

namespace scfa::gal
{

  /**
   * Initializes one empty D3D10 vertex-buffer wrapper with default context and
   * cleared native/staging/lock tracking lanes.
   */
  VertexBufferD3D10::VertexBufferD3D10()
    : context_()
    , nativeBuffer_(nullptr)
    , stagingBuffer_(nullptr)
    , nativeDevice_(nullptr)
    , locked_(false)
    , mappedData_(nullptr)
  {}

  /**
   * Initializes one D3D10 vertex-buffer wrapper from context + native/staging handles.
   */
  VertexBufferD3D10::VertexBufferD3D10(
    const VertexBufferContext* const context,
    ID3D10Device* const nativeDevice,
    ID3D10Buffer* const nativeBuffer,
    ID3D10Buffer* const stagingBuffer
  )
    : context_()
    , nativeBuffer_(nullptr)
    , stagingBuffer_(nullptr)
    , nativeDevice_(nullptr)
    , locked_(false)
    , mappedData_(nullptr)
  {
    DestroyState();
    context_.type_ = context->type_;
    context_.usage_ = context->usage_;
    context_.vertexCount_ = context->vertexCount_;
    context_.stride_ = context->stride_;
    nativeBuffer_ = nativeBuffer;
    stagingBuffer_ = stagingBuffer;
    nativeDevice_ = nativeDevice;
    if (nativeDevice_ != nullptr) {
      nativeDevice_->AddRef();
    }
  }

  /**
   * Releases the device buffers and resets the context, then the `VertexBuffer`
   * base destructor runs (inlined).
   */
  VertexBufferD3D10::~VertexBufferD3D10()
  {
    DestroyState();
  }

  /**
   * Returns the context the buffer was created from.
   */
  VertexBufferContext* VertexBufferD3D10::GetContext()
  {
    return &context_;
  }

  /**
   * std::uint32_t,std::uint32_t,unsigned int Maps the staging buffer with map-flag conversion and returns mapped
   * pointer plus caller byte offset.
   */
  void* VertexBufferD3D10::Lock(
    const unsigned int offset,
    const unsigned int size,
    const MohoD3DLockFlags lockFlags
  )
  {
    static_cast<void>(size);

    if (nativeBuffer_ == nullptr) {
      ThrowGalError("VertexBufferD3D10.cpp", 57, "tried to map a vertex buffer that is not valid");
    }

    if (stagingBuffer_ == nullptr) {
      ThrowGalError("VertexBufferD3D10.cpp", 58, "tried to map a vertex buffer that is not valid");
    }

    if (locked_) {
      ThrowGalError("VertexBufferD3D10.cpp", 59, "vertex buffer map and unmap do not match");
    }

    const auto flags = static_cast<unsigned int>(lockFlags);
    unsigned int mapMode = ((flags * 2U) | (flags >> 1U)) & 3U;
    if (mapMode == 0U) {
      mapMode = 2U;
    }

    const HRESULT result = stagingBuffer_->Map(static_cast<D3D10_MAP>(mapMode), 0U, &mappedData_);
    if (result < 0) {
      ThrowGalErrorFromHresult("VertexBufferD3D10.cpp", 71, result);
    }

    locked_ = true;
    auto* const mappedBytes = static_cast<std::uint8_t*>(mappedData_);
    return mappedBytes + offset;
  }

  /**
   * Unmaps the staging lane and dispatches one native copy from staging to GPU buffer.
   */
  void VertexBufferD3D10::Unlock()
  {
    if (nativeBuffer_ == nullptr) {
      ThrowGalError("VertexBufferD3D10.cpp", 79, "tried to unlock a vertex buffer that is not valid");
    }

    if (!locked_) {
      ThrowGalError("VertexBufferD3D10.cpp", 80, "vertex buffer lock and unlock do not match");
    }

    stagingBuffer_->Unmap();
    nativeDevice_->CopySubresourceRegion(nativeBuffer_, 0U, 0U, 0U, 0U, stagingBuffer_, 0U, nullptr);

    locked_ = false;
    mappedData_ = nullptr;
  }

  /**
   * Releases retained D3D10 buffer/device lanes and resets context metadata.
   */
  void VertexBufferD3D10::DestroyState()
  {
    SafeRelease(nativeBuffer_);
    SafeRelease(stagingBuffer_);
    SafeRelease(nativeDevice_);
    locked_ = false;
    mappedData_ = nullptr;

    const VertexBufferContext resetContext{};
    context_.type_ = resetContext.type_;
    context_.usage_ = resetContext.usage_;
    context_.vertexCount_ = resetContext.vertexCount_;
    context_.stride_ = resetContext.stride_;
  }

  /**
   * Validates and returns the retained native vertex-buffer handle lane.
   */
  ID3D10Buffer* VertexBufferD3D10::GetNativeBufferOrThrow()
  {
    if (nativeBuffer_ == nullptr) {
      ThrowGalError("VertexBufferD3D10.cpp", 115, "vertex buffer not valid");
    }

    return nativeBuffer_;
  }
} // namespace scfa::gal
