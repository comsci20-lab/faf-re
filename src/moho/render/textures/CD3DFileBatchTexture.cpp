// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/textures/CD3DFileBatchTexture.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <utility>

#include <memory>
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/utils/Logging.h"
#include "scfa/gal/RenderProfiler.h"
#include "moho/render/textures/BatchTextureStats.h"
#include "moho/resource/ResourceManager.h"
#include "moho/render/textures/SBatchTextureData.h"
#include "moho/render/textures/SBatchTextureDataFactory.h"
#include "moho/render/textures/UiTexturePrefetch.h"
#include "moho/ui/UiArt.h"

namespace moho
{
  namespace
  {
    struct TextureLookup
    {
      fa::string mFileName;
      std::uint32_t mBorder = 0;

      TextureLookup() = default;

      TextureLookup(
        const fa::string& fileName,
        const std::uint32_t border
      )
        : mFileName()
        , mBorder(border)
      {
        mFileName.assign_owned(fileName.view());
      }

      TextureLookup(
        const char* const fileName,
        const std::uint32_t border
      )
        : mFileName()
        , mBorder(border)
      {
        mFileName.assign_owned(fileName != nullptr ? fileName : "");
      }

      TextureLookup(
        const TextureLookup& other
      )
        : mFileName()
        , mBorder(other.mBorder)
      {
        mFileName.assign_owned(other.mFileName.view());
      }

      TextureLookup& operator=(
        const TextureLookup& other
      )
      {
        if (this == &other) {
          return *this;
        }

        mFileName.tidy(true, 0U);
        mFileName.assign_owned(other.mFileName.view());
        mBorder = other.mBorder;
        return *this;
      }

      TextureLookup(
        TextureLookup&& other
      ) noexcept
        : mFileName(other.mFileName)
        , mBorder(other.mBorder)
      {
        other.mFileName.myRes = 15U;
        other.mFileName.mySize = 0U;
        other.mFileName.bx.buf[0] = '\0';
        other.mBorder = 0U;
      }

      TextureLookup& operator=(
        TextureLookup&& other
      ) noexcept
      {
        if (this == &other) {
          return *this;
        }

        mFileName.tidy(true, 0U);
        mFileName = other.mFileName;
        mBorder = other.mBorder;

        other.mFileName.myRes = 15U;
        other.mFileName.mySize = 0U;
        other.mFileName.bx.buf[0] = '\0';
        other.mBorder = 0U;
        return *this;
      }

      ~TextureLookup()
      {
        mFileName.tidy(true, 0U);
      }
    };

    /**
     * Compares two file-texture lookup keys by border and then filename text.
     */
    [[nodiscard]] bool IsTextureLookupLess(
      const TextureLookup& lhs,
      const TextureLookup& rhs
    )
    {
      if (lhs.mBorder != rhs.mBorder) {
        return lhs.mBorder < rhs.mBorder;
      }
      return lhs.mFileName.view() < rhs.mFileName.view();
    }

    struct TextureLookupLess
    {
      [[nodiscard]] static bool operator()(
        const TextureLookup& lhs,
        const TextureLookup& rhs
      )
      {
        return IsTextureLookupLess(lhs, rhs);
      }
    };

    using FileTextureHandle = std::shared_ptr<CD3DFileBatchTexture>;
    using FileTextureWeakHandle = std::weak_ptr<CD3DFileBatchTexture>;
    using TextureLookupMap = std::map<TextureLookup, FileTextureWeakHandle, TextureLookupLess>;
    using FileTextureRetainQueue = fa::vector<FileTextureHandle>;
    constexpr std::size_t kRetainQueueLimit = 30u;

    TextureLookupMap sTextureMap;
    FileTextureRetainQueue sFileTextures;

    /**
     * Locks one weak file-texture cache handle into a shared handle if the
     * pointed object is still alive.
     */
    [[nodiscard]] FileTextureHandle LockFileTextureWeakHandle(
      const FileTextureWeakHandle& weakTexture
    )
    {
      const FileTextureHandle outTexture = weakTexture.lock();
      return outTexture;
    }

    [[nodiscard]] TextureLookupMap::iterator FindTextureLookupEntry(
      const TextureLookup& lookup
    )
    {
      const TextureLookupMap::iterator it = sTextureMap.lower_bound(lookup);
      if (it == sTextureMap.end()) {
        return it;
      }

      if (IsTextureLookupLess(lookup, it->first) || IsTextureLookupLess(it->first, lookup)) {
        return sTextureMap.end();
      }

      return it;
    }

    /**
     * Moves one file texture to the front of the deferred-delete keepalive queue,
     * deduplicating existing entries and trimming to the fixed retain limit.
     */
    void AddFileBatchTexture(
      const FileTextureHandle& fileTexture
    )
    {
      if (!fileTexture) {
        return;
      }

      for (FileTextureHandle* it = sFileTextures.begin(); it != sFileTextures.end();) {
        if (it->get() == fileTexture.get()) {
          it = sFileTextures.erase(it);
          continue;
        }
        ++it;
      }

      if (sFileTextures.size() >= kRetainQueueLimit && !sFileTextures.empty()) {
        (void)sFileTextures.erase(sFileTextures.end() - 1);
      }

      sFileTextures.push_back(fileTexture);
      for (std::size_t index = sFileTextures.size() - 1u; index != 0u; --index) {
        sFileTextures[index] = sFileTextures[index - 1u];
      }
      sFileTextures[0] = fileTexture;
    }

    /**
     * Removes one matching file texture pointer from the deferred keepalive queue.
     */
    void RemoveFileBatchTexture(
      const FileTextureHandle& fileTexture
    )
    {
      for (FileTextureHandle* it = sFileTextures.begin(); it != sFileTextures.end(); ++it) {
        if (it->get() == fileTexture.get()) {
          (void)sFileTextures.erase(it);
          break;
        }
      }
    }

    /**
     * Loads one decoded `SBatchTextureData` payload through the texture-data factory.
     */
    [[nodiscard]] std::shared_ptr<SBatchTextureData> GetD3DTextureData(
      const char* const filename
    )
    {
      // Go through the resource manager, not straight at the factory. Calling SBatchTextureDataFactory::Load
      // here skips two things the manager does first, and the second one is fatal: it resolves the path
      // through the mounted VFS. Every texture request arrives as a mount-point path such as
      // "/textures/ui/common/scx_menu/small-btn/small_btn_up.dds", while the wait-handle set keys its zip
      // entries by the archive-qualified physical path ("...\gamedata\textures.scd\textures\ui\...").
      // Without the resolve, DISK_MemoryMapFile misses the zip map, falls through to CreateFileW on a path
      // beginning with a backslash, and hands back an empty buffer - so no texture in the game ever loaded,
      // every Bitmap control reported 0x0, and each dialog collapsed onto a single point because MAUI lays
      // controls out relative to one another's size. Added in our engine implementation (in-game launcher):
      // pictures the UI drew in memory (moho/ui/UiArt.h) under their own prefix, which no mounted folder
      // has.
      if (filename != nullptr && uiart::IsMemoryPath(filename)) {
        if (const auto pixels = uiart::FindPixels(filename); pixels != nullptr && pixels->width > 0) {
          std::shared_ptr<SBatchTextureData> data(new SBatchTextureData());
          data->mWidth = static_cast<std::uint32_t>(pixels->width);
          data->mHeight = static_cast<std::uint32_t>(pixels->height);
          data->mLayoutWidth = static_cast<std::uint32_t>(std::max(pixels->logicalWidth, 0));
          data->mLayoutHeight = static_cast<std::uint32_t>(std::max(pixels->logicalHeight, 0));
          data->mRgba.resize(pixels->rgba.size());
          std::copy_n(pixels->rgba.data(), pixels->rgba.size(), data->mRgba.begin());
          return data;
        }
        // a picture the GPU usually draws from its vector form: its texels are drawn once something reads them
        if (
          auto deferred = uiart::FindDeferred(filename);
          deferred != nullptr && deferred->width > 0 && deferred->height > 0
        ) {
          std::shared_ptr<SBatchTextureData> data(new SBatchTextureData());
          data->mWidth = static_cast<std::uint32_t>(deferred->width);
          data->mHeight = static_cast<std::uint32_t>(deferred->height);
          data->mLayoutWidth = static_cast<std::uint32_t>(std::max(deferred->logicalWidth, 0));
          data->mLayoutHeight = static_cast<std::uint32_t>(std::max(deferred->logicalHeight, 0));
          data->mRgbaSource = std::make_shared<SBatchRgbaSource>();
          data->mRgbaSource->draw = [picture = std::move(deferred)](fa::vector<std::uint8_t>& rgba) {
            const std::int64_t start = scfa::gal::RenderProfiler::NowTicks();
            const auto image = picture->draw();
            if (image && image->width == picture->width && image->height == picture->height) {
              rgba.resize(image->rgba.size());
              std::copy_n(image->rgba.data(), image->rgba.size(), rgba.begin());
            }
            batch_texture_stats::OnPicture(scfa::gal::RenderProfiler::NowTicks() - start, true);
          };
          return data;
        }
        const auto bytes = uiart::FindImage(filename);
        return bytes != nullptr && !bytes->empty()
          ? SBatchTextureDataFactory::FromImageBytes(
              reinterpret_cast<const char*>(bytes->data()), static_cast<std::uint32_t>(bytes->size())
            )
          : nullptr;
      }
      scfa::RType* resourceType = SBatchTextureData::sType;
      if (resourceType == nullptr) {
        resourceType = scfa::LookupRType(typeid(SBatchTextureData));
        SBatchTextureData::sType = resourceType;
      }

      return std::static_pointer_cast<SBatchTextureData>(
        RES_GetResource(filename != nullptr ? filename : "", nullptr, resourceType)
      );
    }
  } // namespace

  /**
   * Static-init registration hook for the file-texture lookup map; the map's
   * sentinel storage is constructed by its own static initializer.
   */
  void register_mTextureMap()
  {
    (void)sTextureMap;
  }

  /**
   * Static-init registration hook for the deferred-delete retain queue; the
   * queue's storage is constructed by its own static initializer.
   */
  void register_sFileTextures()
  {
    (void)sFileTextures;
  }

  CD3DFileBatchTexture::CD3DFileBatchTexture(
    const DataHandle& data,
    const std::uint32_t border,
    const fa::string& filename
  )
    : CD3DRawBatchTexture(data, border)
    , mFilename()
    , mCanDelete(false)
  {
    mFilename.assign_owned(filename.view());
  }

  CD3DFileBatchTexture::~CD3DFileBatchTexture()
  {
    mFilename.tidy(true, 0U);
  }

  bool CD3DFileBatchTexture::CanDelete() const
  {
    return mCanDelete;
  }

  void CD3DFileBatchTexture::MarkCanDelete()
  {
    mCanDelete = true;
  }

  void CD3DFileBatchTexture::ClearCanDelete()
  {
    mCanDelete = false;
  }

  const fa::string& CD3DFileBatchTexture::GetFilename() const
  {
    return mFilename;
  }

  void CD3DFileBatchTexture::OnClose(
    CD3DFileBatchTexture* const texture
  )
  {
    if (texture == nullptr) {
      return;
    }

    std::lock_guard<std::recursive_mutex> scopedLock(sResourceLock);

    const TextureLookup lookup(texture->GetFilename(), texture->GetBorder());
    TextureLookupMap::iterator mapIt = FindTextureLookupEntry(lookup);

    if (texture->CanDelete()) {
      if (mapIt != sTextureMap.end()) {
        (void)sTextureMap.erase(mapIt);
      }
      batch_texture_stats::OnDeleted(texture);
      delete texture;
      return;
    }

    FileTextureHandle retainedTexture(texture, &CD3DFileBatchTexture::OnClose);
    texture->MarkCanDelete();
    AddFileBatchTexture(retainedTexture);

    if (mapIt != sTextureMap.end()) {
      mapIt->second = retainedTexture;
      return;
    }

    (void)sTextureMap.insert(
      sTextureMap.lower_bound(lookup), TextureLookupMap::value_type(lookup, FileTextureWeakHandle(retainedTexture))
    );
  }

  std::shared_ptr<CD3DBatchTexture> CD3DBatchTexture::FromFile(
    const scfa::StrArg filename,
    const std::uint32_t border
  )
  {
    std::shared_ptr<CD3DBatchTexture> outTexture;
    const char* const normalizedPath = filename != nullptr ? filename : "";

    std::lock_guard<std::recursive_mutex> scopedLock(sResourceLock);

    const TextureLookup lookup(normalizedPath, border);
    const TextureLookupMap::iterator cachedIt = FindTextureLookupEntry(lookup);
    if (cachedIt != sTextureMap.end()) {
      FileTextureHandle cachedFileTexture = LockFileTextureWeakHandle(cachedIt->second);
      if (cachedFileTexture) {
        if (cachedFileTexture->CanDelete()) {
          RemoveFileBatchTexture(cachedFileTexture);
          cachedFileTexture->ClearCanDelete();
        }

        outTexture = cachedFileTexture;
        return outTexture;
      }
    }

    const bool keepStats = batch_texture_stats::Enabled();
    const std::int64_t loadStart = keepStats ? scfa::gal::RenderProfiler::NowTicks() : 0;
    std::shared_ptr<SBatchTextureData> textureData = GetD3DTextureData(normalizedPath);
    const std::int64_t loadTicks = keepStats ? scfa::gal::RenderProfiler::NowTicks() - loadStart : 0;
    if (!textureData) {
      scfa::Logf("Could not load texture from file: %s", normalizedPath);
      return outTexture;
    }

    FileTextureHandle fileTexture(
      new CD3DFileBatchTexture(textureData, border, lookup.mFileName), &CD3DFileBatchTexture::OnClose
    );
    if (keepStats) {
      batch_texture_stats::OnLoaded(fileTexture.get(), normalizedPath, *textureData, loadTicks);
    }
    if (uiart::IsMemoryPath(normalizedPath)) {
      fileTexture->mVecSource = uiart::FindVecSource(normalizedPath);
    } else {
      ui_texture_prefetch::OnImageLoaded(normalizedPath); // Added in our engine implementation (ui_TexturePrefetch)
    }
    if (cachedIt != sTextureMap.end()) {
      cachedIt->second = fileTexture;
    } else {
      (void)sTextureMap.insert(
        sTextureMap.lower_bound(lookup), TextureLookupMap::value_type(lookup, FileTextureWeakHandle(fileTexture))
      );
    }

    outTexture = fileTexture;
    return outTexture;
  }
} // namespace moho

namespace
{
  struct FileBatchTextureCacheBootstrap
  {
    FileBatchTextureCacheBootstrap()
    {
      moho::register_mTextureMap();
      moho::register_sFileTextures();
    }
  };

  FileBatchTextureCacheBootstrap gFileBatchTextureCacheBootstrap;
} // namespace
