// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <string>
#include <vector>

namespace scfa::editor
{
  /**
   * The view's context menu (a right click that doesn't drag; design §5): the commands it offers, in order ("" a
   * separator). With a selection: what to do with it; without: the camera and the clipboard.
   */
  [[nodiscard]] std::vector<std::string> ViewMenuCommands(bool selection);
} // namespace scfa::editor
