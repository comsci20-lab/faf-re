// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/gal/backends/d3d10/D3D10Private.h"

namespace scfa::gal
{

  /**
   * Initializes one D3D10 vertex-format wrapper from caller format/declaration
   * inputs and rebuilds per-stream stride lanes.
   */
  VertexFormatD3D10::VertexFormatD3D10(
    const std::uint32_t format,
    ID3D10InputLayout* const vertexDeclaration
  )
    : vertexDeclaration_(nullptr)
  {
    formatCode_ = 0x17U;
    Initialize(format, vertexDeclaration);
  }

  /**
   * Releases the input layout and leaves format code `0x17`, then the
   * `VertexFormat` base destructor frees the stride vector (inlined).
   */
  VertexFormatD3D10::~VertexFormatD3D10()
  {
    ResetDeclaration();
  }

  /**
   * Releases the input layout and restores format code `0x17`.
   */
  void VertexFormatD3D10::ResetDeclaration()
  {
    SafeRelease(vertexDeclaration_);
    formatCode_ = 0x17U;
  }

  /**
   * Validates that one retained declaration handle is bound and returns it.
   */
  ID3D10InputLayout* VertexFormatD3D10::ValidateLayoutOrThrow()
  {
    if (vertexDeclaration_ == nullptr) {
      ThrowGalError("VertexFormatD3D10.cpp", 149, "vertex layout not valid");
    }

    return vertexDeclaration_;
  }

  /**
   * Rebinds declaration state, validates static table ownership for the format
   * token, and rebuilds per-stream stride lanes from element records.
   */
  std::uint32_t VertexFormatD3D10::Initialize(
    const std::uint32_t format,
    ID3D10InputLayout* const vertexDeclaration
  )
  {
    ResetDeclaration();
    vertexDeclaration_ = vertexDeclaration;
    formatCode_ = format;

    const D3D10_INPUT_ELEMENT_DESC* const layoutElements = GetVertexLayoutElementsOrThrow(formatCode_);
    const std::uint32_t layoutElementCount = GetVertexLayoutElementCountOrThrow(formatCode_);

    streamStrides_.clear();

    std::uint32_t result = layoutElementCount;
    for (std::uint32_t index = 0; index < layoutElementCount; ++index) {
      const D3D10_INPUT_ELEMENT_DESC& element = layoutElements[index];
      if (streamStrides_.size() <= element.InputSlot) {
        streamStrides_.resize(element.InputSlot + 1U, 0U);
      }

      std::uint32_t& streamStride = streamStrides_[element.InputSlot];
      const std::uint32_t candidate = element.AlignedByteOffset + GetTextureFormatBlockBytes(element.Format);
      result = (streamStride > candidate) ? streamStride : candidate;
      streamStride = result;
    }

    return result;
  }
} // namespace scfa::gal
