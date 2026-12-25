// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CD3DVertexFormat.h"

#include "scfa/core/utils/Global.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/Error.hpp"
#include "scfa/gal/VertexFormat.hpp"

namespace moho
{
  CD3DVertexFormat::CD3DVertexFormat()
    : mFormat()
  {}

  /**
   * Creates gal vertex format `formatCode` on the active device (through
   * `VertexFormat::Create`) and keeps it.
   */
  CD3DVertexFormat::CD3DVertexFormat(
    const std::uint32_t formatCode
  )
    : CD3DVertexFormat()
  {
    mFormat = scfa::gal::VertexFormat::Create(formatCode);
  }

  /**
   * Releases retained gal vertex-format ownership lanes during destruction.
   */
  CD3DVertexFormat::~CD3DVertexFormat() = default;

  /**
   * Returns the number of retained 32-bit vertex-element tokens.
   */
  std::uint32_t CD3DVertexFormat::GetElementCount() const
  {
    const auto* const vertexFormat = mFormat.get();
    if (vertexFormat == nullptr) {
      return 0;
    }

    return static_cast<std::uint32_t>(vertexFormat->streamStrides_.size());
  }

  /**
   * Returns one retained vertex-element token by index.
   */
  std::uint32_t CD3DVertexFormat::GetElement(
    const std::uint32_t elementIndex
  ) const
  {
    const auto* const vertexFormat = mFormat.get();
    if (vertexFormat == nullptr) {
      return 0;
    }

    if (elementIndex >= vertexFormat->streamStrides_.size()) {
      return 0;
    }

    return vertexFormat->streamStrides_.data()[elementIndex];
  }

  /**
   * Binds the retained vertex declaration on the active gal device. A gal error is fatal: the
   * handler hands the error's file, line and text to `scfa::Die`.
   */
  bool CD3DVertexFormat::SetVertexDeclaration()
  {
    scfa::gal::Device* const device = scfa::gal::Device::GetInstance();
    try {
      device->SetVertexDeclaration(mFormat);
    } catch (const scfa::gal::Error& error) {
      scfa::Die("%s(%d) %s", error.GetFile(), error.GetLine(), error.what());
    }
    return true;
  }
} // namespace moho
