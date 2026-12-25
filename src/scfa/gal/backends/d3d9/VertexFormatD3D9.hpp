// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <d3d9.h>

#include "scfa/gal/VertexFormat.hpp"

namespace scfa::gal
{
  /**
   * The D3D9 vertex format: the base's format code and stream strides plus
   * the `IDirect3DVertexDeclaration9` built from that format's element
   * table.
   */
  class VertexFormatD3D9 : public VertexFormat
  {
  public:
    /**
     * Default-constructs an empty format (no declaration, format code 0x17).
     */
    VertexFormatD3D9();

    /**
     * Adopts `vertexDeclaration` as the declaration for format `formatCode`
     * and computes the per-stream strides.
     */
    VertexFormatD3D9(std::uint32_t formatCode, IDirect3DVertexDeclaration9* vertexDeclaration);

    /**
     * Releases the declaration and resets the format code.
     */
    ~VertexFormatD3D9() override;

    /**
     * Returns the declaration, throwing "invalid vertex format" when unset.
     */
    IDirect3DVertexDeclaration9* GetDeclaration();

    /**
     * Releases the declaration and restores format code 0x17.
     */
    void ResetDeclarationState();

    /**
     * Replaces the declaration and format code and rebuilds the stream
     * strides from the format's element table.
     */
    void SetFormatDeclaration(std::uint32_t formatCode, IDirect3DVertexDeclaration9* vertexDeclaration);

  public:
    IDirect3DVertexDeclaration9* vertexDeclaration_;
  };
} // namespace scfa::gal
