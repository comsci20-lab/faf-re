// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

namespace scfa::gal
{
  /**
   * One non-indexed draw: `Device::DrawPrimitive` (slot 47) takes it.
   */
  class DrawContext
  {
  public:
    /**
     * Primitive topology of a draw (`scfa::gal::DrawContext::TOPOLOGY`). Zero is
     * not a topology: both backends throw "invalid topology specified" for it.
     * The values index `D3DPRIMITIVETYPE` one-for-one.
     */
    enum TOPOLOGY
    {
      TOPOLOGY_POINTLIST = 1,
      TOPOLOGY_LINELIST = 2,
      TOPOLOGY_LINESTRIP = 3,
      TOPOLOGY_TRIANGLELIST = 4,
      TOPOLOGY_TRIANGLESTRIP = 5,
    };

    /**
     * Stores the topology, the vertex count and the first vertex.
     */
    DrawContext(TOPOLOGY topology, std::uint32_t vertexCount, std::uint32_t startVertex);

    /**
     * Restores the DrawContext vtable.
     */
    virtual ~DrawContext();

    /**
     * The number of primitives `vertexCount_` vertices make in this
     * topology.
     */
    [[nodiscard]] std::uint32_t GetPrimitiveCount() const;

    /**
     * Converts `count` vertices (or indices) into a primitive count for `topology`, throwing `scfa::gal::Error`
     * ("DrawContext.cpp") when the count does not fit the topology or the topology is unknown.
     */
    [[nodiscard]] static std::uint32_t CountPrimitives(TOPOLOGY topology, std::uint32_t count);

    TOPOLOGY topology_;
    std::uint32_t vertexCount_; // D3D10 Draw takes it as is; D3D9 converts it
    std::uint32_t startVertex_;
  };
} // namespace scfa::gal
