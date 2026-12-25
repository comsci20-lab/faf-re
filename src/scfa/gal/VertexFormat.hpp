// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/utils/NonCopyable.h"
#include <memory>
#include "legacy/containers/Vector.h"

namespace scfa::gal
{
  /**
   * A vertex declaration as the device binds it: the gal vertex-format code
   * and the byte stride of every vertex stream the declaration reads. Both
   * backends derive from it and add their native declaration object
   * (`IDirect3DVertexDeclaration9` / `ID3D10InputLayout`).
   *
   * The two fields belong to this class, not to the backends: the base
   * constructor builds the stride vector, and each backend destructor ends by
   * reinstalling this vtable and freeing that vector - the inlined
   * `~VertexFormat`.
   */
  class VertexFormat : private scfa::NonCopyable
  {
  public:
    /**
     * Installs the base vtable and constructs the empty stride vector. The
     * format code is left for the backend to set.
     */
    VertexFormat();

    /**
     * Frees the stride vector. Both backend destructors inline it.
     */
    virtual ~VertexFormat() = 0;

    /**
     * Creates gal vertex format `formatCode` on the active device.
     * `CD3DVertexFormat`'s constructor is its caller.
     */
    static std::shared_ptr<VertexFormat> Create(std::uint32_t formatCode);

    std::uint32_t formatCode_;
    fa::vector<std::uint32_t> streamStrides_; // byte stride per vertex stream
  };
} // namespace scfa::gal
