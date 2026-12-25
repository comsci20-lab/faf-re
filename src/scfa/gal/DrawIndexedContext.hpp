// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/gal/DrawContext.hpp"

namespace scfa::gal
{
  /**
   * One indexed draw: `Device::DrawIndexedPrimitive` (slot 46) takes it.
   * The fields are the arguments of `IDirect3DDevice9::DrawIndexedPrimitive`,
   * except that the index count stands where the primitive count goes.
   */
  class DrawIndexedContext
  {
  public:
    /**
     * Zeroes every field.
     */
    DrawIndexedContext();

    /**
     * A draw whose minimum vertex index is zero.
     */
    DrawIndexedContext(
      DrawContext::TOPOLOGY topology,
      std::uint32_t vertexCount,
      std::uint32_t indexCount,
      std::uint32_t startIndex,
      std::uint32_t baseVertexIndex
    );

    /**
     * A draw with an explicit minimum vertex index.
     */
    DrawIndexedContext(
      DrawContext::TOPOLOGY topology,
      std::uint32_t minVertexIndex,
      std::uint32_t vertexCount,
      std::uint32_t indexCount,
      std::uint32_t startIndex,
      std::int32_t baseVertexIndex
    );

    /**
     * Restores the DrawIndexedContext vtable.
     */
    virtual ~DrawIndexedContext();

    /**
     * The number of primitives `indexCount_` indices make in this
     * topology.
     */
    [[nodiscard]] std::uint32_t GetPrimitiveCount() const;

    DrawContext::TOPOLOGY topology_;
    std::uint32_t minVertexIndex_;
    std::uint32_t vertexCount_;
    std::uint32_t indexCount_; // D3D10 DrawIndexed takes it as is; D3D9 converts it
    std::uint32_t startIndex_;
    std::int32_t baseVertexIndex_;
  };
} // namespace scfa::gal
