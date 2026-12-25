// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/render/ID3DVertexFormat.h"

namespace moho
{
  class CD3DVertexFormat final : public ID3DVertexFormat
  {
  public:
    using FormatHandle = ID3DVertexFormat::FormatHandle;

  private:
    CD3DVertexFormat();

  public:
    /**
     * Requests one gal vertex-format wrapper for the incoming format token and
     * stores retained ownership.
     */
    explicit CD3DVertexFormat(std::uint32_t formatCode);

    /**
     * Releases retained vertex-format ownership lanes before object teardown.
     */
    ~CD3DVertexFormat();

    /**
     * Returns the number of retained 32-bit vertex-element tokens.
     */
    std::uint32_t GetElementCount() const override;

    /**
     * Returns one retained vertex-element token by index.
     */
    std::uint32_t GetElement(std::uint32_t elementIndex) const override;

    /**
     * Binds the retained vertex declaration on the active gal device.
     */
    bool SetVertexDeclaration() override;

  public:
    FormatHandle mFormat;
  };
} // namespace moho
