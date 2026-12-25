// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <d3d10.h>

#include "scfa/gal/D3D9Utils.h"
#include "scfa/gal/VertexBuffer.hpp"
#include "scfa/gal/VertexBufferContext.hpp"

namespace scfa
{
  namespace gal
  {
    class VertexBufferD3D10 : public VertexBuffer
    {
    public:
      /**
       * Initializes one empty D3D10 vertex-buffer wrapper with default context
       * and cleared native/staging/lock tracking lanes.
       */
      VertexBufferD3D10();

      /**
       * Initializes one D3D10 vertex-buffer wrapper from context + native/staging handles.
       */
      VertexBufferD3D10(
        const VertexBufferContext* context,
        ID3D10Device* nativeDevice,
        ID3D10Buffer* nativeBuffer,
        ID3D10Buffer* stagingBuffer
      );
      /**
       * Releases the device buffers and resets the context.
       */
      ~VertexBufferD3D10() override;
      /**
       * Returns the context the buffer was created from.
       */
      VertexBufferContext* GetContext() override;
      /**
       * std::uint32_t,std::uint32_t,unsigned int Maps the staging buffer with map-flag conversion and returns mapped
       * pointer plus caller byte offset.
       */
      void* Lock(unsigned int offset, unsigned int size, MohoD3DLockFlags lockFlags) override;

      /**
       * Unmaps the staging lane and dispatches one native copy from staging to GPU buffer.
       */
      void Unlock() override;

      /**
       * Releases retained D3D10 buffer/device lanes and resets context metadata.
       */
      void DestroyState();

      /**
       * Validates and returns the retained native vertex-buffer handle lane.
       */
      ID3D10Buffer* GetNativeBufferOrThrow();

    public:
      VertexBufferContext context_{};
      ID3D10Buffer* nativeBuffer_ = nullptr;
      ID3D10Buffer* stagingBuffer_ = nullptr; // what Lock maps; Unlock copies it into nativeBuffer_
      ID3D10Device* nativeDevice_ = nullptr;  // held (AddRef) for that copy
      bool locked_ = false;
      void* mappedData_ = nullptr;
    };
  } // namespace gal
} // namespace scfa
