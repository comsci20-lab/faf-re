// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/render/textures/SBatchTextureData.h"
#include "moho/resource/ResourceFactory.h"

namespace moho
{
  class SBatchTextureDataFactory final : public ResourceFactory<SBatchTextureData>
  {
  public:
    SBatchTextureDataFactory() = default;

    ~SBatchTextureDataFactory() = default;

    /**
     * Decodes one mapped texture payload through the active D3D9 device and
     * stores DXT blocks into `SBatchTextureData`.
     */
    std::shared_ptr<SBatchTextureData> LoadImpl(scfa::StrArg path) override;

    /**
     * Added in our engine implementation (in-game launcher, moho/ui/UiArt.h): what LoadImpl does after reading the
     * file, for an image file's bytes held in memory.
     */
    [[nodiscard]] static std::shared_ptr<SBatchTextureData> FromImageBytes(const char* bytes, std::uint32_t size);
  };

  /**
   * Registers the `batch_textures` prefetch key against `SBatchTextureData`
   * runtime type metadata.
   */
  void register_SBatchTextureDataPrefetchType();

  /**
   * Startup thunk that forwards to `register_SBatchTextureDataPrefetchType`.
   */
  void register_PrefetchType_batch_textures();
} // namespace moho
