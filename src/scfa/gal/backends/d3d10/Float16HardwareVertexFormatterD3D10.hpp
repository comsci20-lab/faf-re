// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/gal/MeshFormatter.h"

namespace scfa::gal
{
  class Float16HardwareVertexFormatterD3D10 : public MeshFormatter
  {
  public:
    /**
     * Initializes one D3D10 float16 hardware vertex-formatter instance.
     */
    Float16HardwareVertexFormatterD3D10();

    /**
     * Nothing of its own; reinstalls the base `MeshFormatter` vtable.
     */
    ~Float16HardwareVertexFormatterD3D10() override;

    [[nodiscard]] bool AllowMeshInstancing() override;

    [[nodiscard]] std::shared_ptr<VertexFormat> CreateVertexFormat(std::int32_t layoutVariant) override;

    [[nodiscard]] std::uint32_t GetVertexStride(std::int32_t streamClass, std::int32_t sizeVariant) override;

    void WriteFormattedVertex(
      std::int32_t streamClass,
      void* destinationVertex,
      const MeshVertex& sourceVertex,
      std::int32_t writeVariant
    ) override;
  };
} // namespace scfa::gal
