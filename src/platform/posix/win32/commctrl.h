// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

// Engine addition (issue #255): <commctrl.h> for the Linux client. The Windows common controls
// have nothing to register here.

#include <Windows.h>

inline void InitCommonControls() noexcept {}
