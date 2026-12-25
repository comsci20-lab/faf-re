// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/utils/NonCopyable.h"
#include "scfa/core/containers/FastVector.h"
#include "scfa/core/containers/String.h"

namespace moho
{
  struct ResourceWatch;

  /**
   * Something that wants to hear when a resource it loaded changes on disk
   * (`Mesh`, `SkyDome`). Passing one to `RES_GetResource` registers a
   * `ResourceWatch`; the manager calls `OnResourceChanged` when the file
   * changes.
   */
  class CResourceWatcher : private scfa::NonCopyable
  {
  public:
    /**
     * Also inlined in the `Mesh` and `SkyDome` constructors.
     */
    CResourceWatcher() = default;

    /**
     * Called by `ResourceManager::OnDiskWatchEvent` with the watched path.
     */
    virtual void OnResourceChanged(scfa::StrArg resourcePath) = 0;

    /**
     * Hands any remaining watches to `ResourceManager::DetachWatcher`, then
     * the vector's own destructor frees its heap block.
     */
    ~CResourceWatcher();

    scfa::fastvector_n<ResourceWatch*, 2> mWatches;
  };
} // namespace moho
