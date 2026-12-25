// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/resource/ResourceFactory.h"

#include "moho/misc/FileWaitHandleSet.h"
#include "moho/resource/RScmResource.h"
#include "moho/resource/ResourceManager.h"
#include "moho/resource/SScmFile.h"

namespace
{
  /**
   * The process-lifetime `.scm` factory; constructing it attaches it to the
   * resource manager and destroying it detaches it.
   */
  moho::CScmResourceFactory sScmResourceFactory;
} // namespace

namespace moho
{
  ResourceFactoryBase::ResourceFactoryBase()
  {
    RES_GetResourceManager()->AttachFactory(this);
  }

  ResourceFactoryBase::~ResourceFactoryBase()
  {
    RES_GetResourceManager()->DetachFactory(this);
  }

  /**
   * Reads one SCM file and wraps it in an `RScmResource`; a missing file or one shorter than the 0x30-byte header loads
   * as nothing. The resource shares the file buffer's own owner.
   */
  std::shared_ptr<RScmResource> CScmResourceFactory::LoadImpl(
    const scfa::StrArg path
  )
  {
    const scfa::MemBuffer<char> fileBytes = DISK_ReadFile(path);
    if (fileBytes.mBegin == nullptr) {
      return {};
    }

    const std::size_t byteCount = fileBytes.Size();
    if (byteCount < 0x30u) {
      return {};
    }

    const std::shared_ptr<const SScmFile> scmFile(fileBytes.mData, reinterpret_cast<const SScmFile*>(fileBytes.mBegin));

    const std::shared_ptr<RScmResource> resource(new RScmResource(path, scmFile));
    if (!RScmResource::KeepGeometry()) {
      resource->DropGeometry();
    }
    return resource;
  }
} // namespace moho
