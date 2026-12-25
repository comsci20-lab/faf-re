// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/textures/SBatchTextureDataFactory.h"

#include <cstdint>
#include <typeinfo>

#include "scfa/core/reflection/Reflection.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/DeviceContext.hpp"
#include "moho/misc/FileWaitHandleSet.h"
#include "moho/resource/ResourceManager.h"
#include "moho/serialization/PrefetchHandleBase.h"

namespace moho
{
  std::shared_ptr<SBatchTextureData> SBatchTextureDataFactory::LoadImpl(
    const scfa::StrArg path
  )
  {
    if (path == nullptr || !scfa::gal::Device::IsReady()) {
      return {};
    }

    const scfa::MemBuffer<const char> mappedFile = DISK_MemoryMapFile(path);
    return FromImageBytes(mappedFile.mBegin, static_cast<std::uint32_t>(mappedFile.mEnd - mappedFile.mBegin));
  }

  std::shared_ptr<SBatchTextureData> SBatchTextureDataFactory::FromImageBytes(
    const char* const bytes,
    const std::uint32_t size
  )
  {
    if (!scfa::gal::Device::IsReady()) {
      return {};
    }
    std::shared_ptr<SBatchTextureData> decodedData(new SBatchTextureData());

    scfa::MemBuffer<char> decodedBlocks;
    scfa::gal::Device* const device = scfa::gal::Device::GetInstance();
    if (device == nullptr) {
      return {};
    }

    device->GetTexture2D(
      bytes, size, &decodedBlocks, &decodedData->mWidth, reinterpret_cast<int*>(&decodedData->mHeight)
    );

    if (!CopyBatchTextureDataFromMemBuffer(*decodedData, decodedBlocks)) {
      return {};
    }
    return decodedData;
  }

  void register_SBatchTextureDataPrefetchType()
  {
    // Changed in our engine implementation: by type_info, resolved at first use (static-init order, see
    // RES_RegisterPrefetchType).
    if (SBatchTextureData::sType != nullptr) {
      RES_RegisterPrefetchType("batch_textures", SBatchTextureData::sType);
    } else {
      RES_RegisterPrefetchType("batch_textures", typeid(SBatchTextureData));
    }
  }

  void register_PrefetchType_batch_textures()
  {
    register_SBatchTextureDataPrefetchType();
  }
} // namespace moho

namespace
{
  /**
   * The process-lifetime batch-texture factory; constructing it attaches it to
   * the resource manager. Defined ahead of the bootstrap below.
   */
  moho::SBatchTextureDataFactory sBatchTextureDataFactory;

  struct SBatchTextureDataFactoryBootstrap
  {
    SBatchTextureDataFactoryBootstrap()
    {
      moho::register_PrefetchType_batch_textures();
    }
  };

  SBatchTextureDataFactoryBootstrap gSBatchTextureDataFactoryBootstrap;
} // namespace
