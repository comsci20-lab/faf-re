// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/containers/String.h"
#include "legacy/containers/String.h"
#include "legacy/containers/Vector.h"

namespace moho
{
  struct SDiskFileInfo;

  class CVirtualFileSystem
  {
  public:
    /**
     * Releases virtual file-system implementations through the abstract vtable.
     */
    virtual ~CVirtualFileSystem();

    /**
     * Resolves one mounted path and fills disk metadata for the first matching entry.
     */
    virtual fa::string* FindFile(fa::string* outPath, scfa::StrArg sourcePath, SDiskFileInfo* outInfo) = 0;

    /**
     * Maps an on-disk path to its mounted virtual-file-system path.
     */
    virtual fa::string* ToMountedPath(fa::string* outPath, scfa::StrArg sourcePath) = 0;

    /**
     * Returns metadata for one mounted file path.
     */
    virtual bool GetFileInfo(scfa::StrArg sourcePath, SDiskFileInfo* outInfo) = 0;

    /**
     * Enumerates files under one mounted prefix and appends normalized results.
     */
    virtual void EnumerateFiles(
      scfa::StrArg mountPrefix,
      scfa::StrArg queryPath,
      bool allowPrefixWildcard,
      fa::vector<fa::string>* outPaths
    ) = 0;

    /**
     * Enumerates child path entries under one mounted prefix.
     */
    virtual void EnumerateChildren(scfa::StrArg mountPrefix, fa::vector<fa::string>* outPaths) = 0;
  };
} // namespace moho
