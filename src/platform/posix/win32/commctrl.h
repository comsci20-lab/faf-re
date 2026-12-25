// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation (issue #255): <commctrl.h> for the Linux client. The
// Windows common controls have nothing to register here.

#include <Windows.h>

inline void InitCommonControls() noexcept {}
