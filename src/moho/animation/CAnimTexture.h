// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/utils/SharedPtrUtils.h"
#include "legacy/containers/String.h"
#include "legacy/containers/Vector.h"
#include "moho/misc/CountedObject.h"

namespace moho
{
  class ID3DTextureSheet;

  class CAnimTexture final : public CountedObject
  {
  public:
    using FrameRef = std::shared_ptr<ID3DTextureSheet>;

    /**
     * Initializes intrusive refcount/name storage and loads numbered texture frames.
     */
    explicit CAnimTexture(const char* baseTextureName);

    /**
     * Removes this instance from the global animation-texture cache and releases
     * owned frame/name storage.
     */
    ~CAnimTexture() override;

    /**
     * Finds a cached animation texture by name or constructs/caches a new one.
     * Returned pointer carries one intrusive reference (`mRefCount` incremented).
     */
    [[nodiscard]] static CAnimTexture* FindOrCreate(const char* baseTextureName);

    /**
     * Samples a frame by positive-wrapped frame index and returns a shared copy of it (empty when there is no
     * frame at that index).
     */
    void GetFrameAt(FrameRef& outFrame, float frameIndex) const;

    CAnimTexture(const CAnimTexture&) = delete;
    CAnimTexture& operator=(const CAnimTexture&) = delete;
    CAnimTexture(CAnimTexture&&) = delete;
    CAnimTexture& operator=(CAnimTexture&&) = delete;

  private:
    /**
     * Stores source texture name and loads sequential numbered frames.
     */
    void LoadFramesFromBaseName(const char* baseTextureName);

    /**
     * Increments the trailing numeric suffix in-place and wraps carries to `0`.
     * Returns false only when no suitable numeric suffix exists.
     */
    static bool IncrementFrameNameSuffix(fa::string& textureName);

    /**
     * Appends one frame reference to internal storage, retaining `pi`.
     */
    void AppendFrameRef(const FrameRef& frame);

  public:
    fa::vector<FrameRef> mFrames;
    fa::string mBaseTextureName;
  };

  /**
   * `fmod(value, range)` through the MSVC8 CRT, shifted by `range` when the remainder's sign differs from the range's.
   * Shared by CAnimTexture frame sampling and CAnimationManipulator looping time; callers keep `range` non-zero.
   */
  [[nodiscard]] float WrapPositiveModulo(float value, float range) noexcept;
} // namespace moho
