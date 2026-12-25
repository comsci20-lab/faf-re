// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <memory>
#include "scfa/core/containers/String.h"
#include "legacy/containers/String.h"
#include "moho/render/textures/CD3DRawBatchTexture.h"

namespace moho
{
  class CD3DFileBatchTexture final : public CD3DRawBatchTexture
  {
  public:
    /**
     * boost::shared_ptr<moho::SBatchTextureData>,unsigned int,std::string const &
     *
     * Constructs one file-backed raw batch texture and stores the lookup filename.
     */
    CD3DFileBatchTexture(const DataHandle& data, std::uint32_t border, const fa::string& filename);

    /**
     * Releases owned filename storage and runs base raw-batch-texture teardown.
     */
    ~CD3DFileBatchTexture() override;

    /**
     * Returns whether this file texture is currently marked for deferred delete.
     */
    [[nodiscard]] bool CanDelete() const;

    /**
     * Marks this texture as eligible for deferred delete on close.
     */
    void MarkCanDelete();

    /**
     * Clears deferred-delete mark so this texture can be reused.
     */
    void ClearCanDelete();

    /**
     * Returns the stored filename key used by the texture cache.
     */
    [[nodiscard]] const fa::string& GetFilename() const;

    /**
     * Custom shared-pointer close callback that either defers deletion into the
     * file-texture retain queue or finalizes destruction.
     */
    static void OnClose(CD3DFileBatchTexture* texture);

  public:
    fa::string mFilename;
    bool mCanDelete = false;
  };

  /**
   * Startup thunk that materializes the global file-texture lookup map storage.
   */
  void register_mTextureMap();

  /**
   * Startup thunk that materializes the global file-texture retain queue storage.
   */
  void register_sFileTextures();
} // namespace moho
