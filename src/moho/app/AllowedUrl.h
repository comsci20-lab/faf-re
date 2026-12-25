// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <string>

namespace moho
{
  /**
   * Opens `url` with the desktop's handler when its scheme is one of DISK_GetAllowedProtocols.
   */
  void OpenAllowedUrl(const std::wstring& url);
} // namespace moho
