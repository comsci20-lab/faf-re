// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The map editor's entry point (.plans/map-editor). scfa_engine carries the game's WinMain, so
// the editor starts here instead (/ENTRY:mainCRTStartup in src/editor/CMakeLists.txt).

#include "editor/EdApp.h"

int main()
{
  return scfa::editor::RunEditor();
}
