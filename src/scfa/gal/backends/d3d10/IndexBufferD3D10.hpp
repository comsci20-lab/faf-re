// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <d3d10.h>

#include "scfa/gal/D3D9Utils.h"
#include "scfa/gal/IndexBuffer.hpp"
#include "scfa/gal/IndexBufferContext.hpp"

namespace scfa
{
  namespace gal
  {
    class IndexBufferD3D10 : public IndexBuffer
    {
    public:
      /**
       * Initializes one empty D3D10 index-buffer wrapper with default context
       * and cleared native/staging/lock tracking lanes.
       */
      IndexBufferD3D10();

      /**
       * Initializes one D3D10 index-buffer wrapper from context + native/staging handles.
       */
      IndexBufferD3D10(
        const IndexBufferContext* context,
        ID3D10Device* nativeDevice,
        ID3D10Buffer* nativeBuffer,
        ID3D10Buffer* stagingBuffer
      );
      /**
       * Releases the device buffers and resets the context.
       */
      ~IndexBufferD3D10() override;
      /**
       * Returns the context the buffer was created from.
       */
      IndexBufferContext* GetContext() override;
      /**
       * std::uint32_t,std::uint32_t,unsigned int Maps the staging buffer with map-flag conversion and returns mapped
       * data.
       */
      std::int16_t* Lock(unsigned int offset, unsigned int size, MohoD3DLockFlags lockFlags) override;

      /**
       * Unmaps the staging lane and dispatches one native copy from staging to GPU buffer.
       */
      void Unlock() override;

      /**
       * Releases retained D3D10 buffer/device lanes and resets context metadata.
       */
      void DestroyState();

      /**
       * Validates and returns the retained native index-buffer handle lane.
       */
      ID3D10Buffer* GetNativeBufferOrThrow();

    public:
      IndexBufferContext context_{};
      ID3D10Buffer* nativeBuffer_ = nullptr;
      ID3D10Buffer* stagingBuffer_ = nullptr; // what Lock maps; Unlock copies it into nativeBuffer_
      ID3D10Device* nativeDevice_ = nullptr;  // held (AddRef) for that copy
      bool locked_ = false;
      void* mappedData_ = nullptr;
    };
  } // namespace gal
} // namespace scfa
