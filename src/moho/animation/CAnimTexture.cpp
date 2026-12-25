// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CAnimTexture.h"

#include "legacy/math/X87Math.h"

#include "moho/misc/FileWaitHandleSet.h"
#include "moho/misc/ID3DDeviceResources.h"
#include "moho/render/d3d/CD3DDevice.h"
#include "moho/render/d3d/RD3DTextureResource.h"

#include <cmath>

#include "legacy/containers/Map.h"

namespace moho
{
  /**
   * `moho::sAnimTextureMap`: a string-keyed map of texture pointers.
   */
  fa::map<fa::string, CAnimTexture*> sAnimTextureMap;
} // namespace moho

namespace
{
  [[nodiscard]] std::int32_t FloorToIndex(
    const float value
  ) noexcept
  {
    return static_cast<std::int32_t>(std::floor(value));
  }

} // namespace

namespace moho
{

  /**
   * Initializes intrusive refcount/name storage and loads numbered texture frames.
   */
  CAnimTexture::CAnimTexture(
    const char* const baseTextureName
  )
  {
    mRefCount = 0;
    LoadFramesFromBaseName(baseTextureName);
  }

  /**
   * Removes this instance from the global animation-texture cache and releases
   * owned frame/name storage.
   */
  CAnimTexture::~CAnimTexture()
  {
    // Drop this texture's cache entry, by name first and by a full scan when
    // the name no longer resolves to this instance. `mFrames` and
    // `mBaseTextureName` are torn down by their own destructors afterwards.
    const auto cached = sAnimTextureMap.find(mBaseTextureName);
    if (cached != sAnimTextureMap.end() && cached->second == this) {
      if (sAnimTextureMap.size() == 1U) {
        sAnimTextureMap.clear();
      } else {
        sAnimTextureMap.erase(cached);
      }
      return;
    }

    for (auto it = sAnimTextureMap.begin(); it != sAnimTextureMap.end(); ++it) {
      if (it->second != this) {
        continue;
      }

      if (sAnimTextureMap.size() == 1U) {
        sAnimTextureMap.clear();
      } else {
        sAnimTextureMap.erase(it);
      }
      break;
    }
  }

  /**
   * Finds a cached animation texture by name or constructs/caches a new one.
   * Returned pointer carries one intrusive reference (`mRefCount` incremented).
   */
  CAnimTexture* CAnimTexture::FindOrCreate(
    const char* const baseTextureName
  )
  {
    const char* const keyText = baseTextureName ? baseTextureName : "";
    const fa::string key(keyText);

    const auto cached = sAnimTextureMap.find(key);
    if (cached != sAnimTextureMap.end()) {
      if (cached->second != nullptr) {
        ++cached->second->mRefCount;
      }
      return cached->second;
    }

    auto* const created = new CAnimTexture(keyText);
    if (!created) {
      return nullptr;
    }

    sAnimTextureMap[key] = created;
    ++created->mRefCount;
    return created;
  }

  /**
   * Samples a frame by positive-wrapped frame index and returns a shared copy of it (empty when there is no
   * frame at that index).
   */
  void CAnimTexture::GetFrameAt(
    FrameRef& outFrame,
    const float frameIndex
  ) const
  {
    outFrame.reset();
    if (mFrames.empty()) {
      return;
    }

    const auto count = static_cast<std::int32_t>(mFrames.size());
    const float wrappedFrame = WrapPositiveModulo(frameIndex, static_cast<float>(count));
    const std::int32_t index = FloorToIndex(wrappedFrame);
    if (index < 0) {
      return;
    }

    if (index >= count) {
      return;
    }

    outFrame = mFrames[static_cast<std::size_t>(index)];
  }

  /**
   * Stores source texture name and loads sequential numbered frames.
   */
  void CAnimTexture::LoadFramesFromBaseName(
    const char* const baseTextureName
  )
  {
    mFrames.clear();
    mBaseTextureName.assign_owned(baseTextureName);

    fa::string frameName{};
    frameName.tidy(false, 0U);
    frameName.assign_owned(baseTextureName);

    // Every frame goes through the device resource cache with the fallback
    // texture allowed, so a frame is appended unconditionally; the loop only
    // stops when the name has no numeric suffix left to bump or the next
    // numbered file is not on the virtual file system.
    while (true) {
      ID3DDeviceResources::TextureResourceHandle textureResource{};
      D3D_GetDevice()->GetResources()->GetTexture(textureResource, frameName.c_str(), nullptr, true);
      AppendFrameRef(std::static_pointer_cast<ID3DTextureSheet>(textureResource));

      if (!IncrementFrameNameSuffix(frameName)) {
        break;
      }
      const FWaitHandleSet* const waitHandleSet = FILE_GetWaitHandleSet();
      if (
        waitHandleSet == nullptr || waitHandleSet->mHandle == nullptr ||
        !waitHandleSet->mHandle->GetFileInfo(frameName.c_str(), nullptr)
      ) {
        break;
      }
    }

    frameName.tidy(true, 0U);
  }

  /**
   * Increments the trailing numeric suffix in-place and wraps carries to `0`.
   * Returns false only when no suitable numeric suffix exists.
   */
  bool CAnimTexture::IncrementFrameNameSuffix(
    fa::string& textureName
  )
  {
    if (!textureName.basic_sanity() || textureName.empty()) {
      return false;
    }

    char* const chars = textureName.raw_data_mut_unsafe();
    std::int32_t digitIndex = static_cast<std::int32_t>(textureName.size()) - 1;
    while (digitIndex >= 0) {
      const char c = chars[digitIndex];
      if (c >= '0' && c <= '9') {
        break;
      }
      --digitIndex;
    }

    if (digitIndex < 0) {
      return false;
    }

    // The digit run must sit directly before the extension (or at the very end)
    // - `find_last_of("0123456789")`, then `buf[last + 1] != '.'` returns
    // false. "flare_0001.dds" advances; "eg_boulder006_albedo.dds" is one
    // frame, never an animation through its numbered siblings.
    if (static_cast<std::size_t>(digitIndex + 1) < textureName.size() && chars[digitIndex + 1] != '.') {
      return false;
    }

    while (digitIndex >= 0) {
      const char current = chars[digitIndex];
      if (current < '0' || current > '9') {
        return true;
      }

      if (current < '9') {
        chars[digitIndex] = static_cast<char>(current + 1);
        return true;
      }

      chars[digitIndex] = '0';
      --digitIndex;
    }

    return true;
  }

  /**
   * Appends one shared frame reference to internal storage.
   */
  void CAnimTexture::AppendFrameRef(
    const FrameRef& frame
  )
  {
    mFrames.push_back(frame);
  }

} // namespace moho
