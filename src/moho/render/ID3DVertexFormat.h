// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include <memory>

namespace scfa::gal
{
  class VertexFormat;
}

namespace moho
{
  class ID3DVertexFormat
  {
  public:
    using FormatHandle = std::shared_ptr<scfa::gal::VertexFormat>;

    ID3DVertexFormat();

    /**
     * Returns the number of 32-bit vertex-element tokens retained by this format.
     */
    virtual std::uint32_t GetElementCount() const = 0;

    /**
     * Returns one packed vertex-element token by element index.
     */
    virtual std::uint32_t GetElement(std::uint32_t elementIndex) const = 0;

    /**
     * Binds this format's retained declaration on the active gal device.
     */
    virtual bool SetVertexDeclaration() = 0;
  };
} // namespace moho
