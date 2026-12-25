// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <d3d10.h>

#include "scfa/gal/VertexFormat.hpp"

namespace scfa::gal
{
  /**
   * The D3D10 vertex format: the base's format code and stream strides plus
   * the `ID3D10InputLayout` built against the signature effect.
   */
  class VertexFormatD3D10 : public VertexFormat
  {
  public:
    /**
     * Adopts `vertexDeclaration` as the input layout for format `format`
     * and computes the per-stream strides.
     */
    VertexFormatD3D10(std::uint32_t format, ID3D10InputLayout* vertexDeclaration);

    /**
     * Releases the input layout and resets the format code.
     */
    ~VertexFormatD3D10() override;

    /**
     * Returns the input layout, throwing "invalid vertex layout" when unset.
     */
    ID3D10InputLayout* ValidateLayoutOrThrow();

    /**
     * Replaces the input layout and format code and rebuilds the stream
     * strides from the format's element table.
     */
    std::uint32_t Initialize(std::uint32_t format, ID3D10InputLayout* vertexDeclaration);

    /**
     * Releases the input layout and restores format code 0x17.
     */
    void ResetDeclaration();

  public:
    ID3D10InputLayout* vertexDeclaration_ = nullptr;
  };
} // namespace scfa::gal
