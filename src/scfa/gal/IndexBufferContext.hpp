// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

namespace scfa::gal
{
  class IndexBufferContext
  {
  public:
    /**
     * Initializes index-buffer context metadata lanes to zero.
     */
    IndexBufferContext();

    /**
     * Initializes index-buffer context lanes from explicit
     * `size/format/type` payload values.
     */
    IndexBufferContext(std::uint32_t size, std::uint32_t format, std::uint32_t type);

    /**
     * Copies index-buffer metadata payload lanes from another context.
     */
    IndexBufferContext& AssignFrom(const IndexBufferContext& other);

    virtual ~IndexBufferContext();

  public:
    std::uint32_t format_ = 0;
    std::uint32_t size_ = 0;
    std::uint32_t type_ = 0;
  };
} // namespace scfa::gal
