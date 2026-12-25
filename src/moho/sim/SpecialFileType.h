// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

namespace moho
{
  /**
   * Enumerates profile-scoped special file buckets used by save/replay/screenshot
   * helper APIs.
   */
  enum ESpecialFileType : std::int32_t
  {
    SaveGame = 0,
    Replay = 1,
    Screenshot = 2,
    CampaignSave = 3,
  };
} // namespace moho
