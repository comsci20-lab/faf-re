// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/resource/CResourceWatcher.h"

#include "moho/resource/ResourceManager.h"

namespace moho
{
  /**
   * Hands any remaining watches to the resource manager, which frees them
   * and resets the vector to its inline storage.
   */
  CResourceWatcher::~CResourceWatcher()
  {
    if (!mWatches.empty()) {
      RES_GetResourceManager()->DetachWatcher(this);
    }
  }
} // namespace moho
