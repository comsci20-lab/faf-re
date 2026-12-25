// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/render/textures/CD3DBatchTexture.h"

namespace moho
{
  class CD3DSolidBatchTexture final : public CD3DBatchTexture
  {
  public:
    /**
     * unsigned int Initializes one 2x2 solid-color batch texture payload and clears retained dynamic-sheet ownership.
     */
    explicit CD3DSolidBatchTexture(std::uint32_t rgba);

    /**
     * Removes this solid texture from the global color cache and releases base
     * batch-texture ownership.
     */
    ~CD3DSolidBatchTexture() override;

    /**
     * Emits a fixed 2x2 DXT payload for one solid RGBA color into a locked
     * dynamic-sheet destination.
     */
    void BuildTextureData(void* destination, std::uint32_t destinationPitchBytes) override;

    /**
     * unsigned int,unsigned int
     *
     * Returns the solid color's alpha component.
     */
    [[nodiscard]] std::uint8_t GetAlphaAt(std::uint32_t x, std::uint32_t y) const override;

  public:
    std::uint32_t mColor;
  };

  /**
   * Startup thunk that materializes the global solid-texture cache map storage.
   */
  void register_sSolidTextureMap();
} // namespace moho
