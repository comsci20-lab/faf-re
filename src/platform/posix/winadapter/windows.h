// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation (issue #255): <windows.h> for the Linux client's files
// that are compiled with DirectX-Headers' Win32 adapter instead of the POSIX <Windows.h>
// (cmake/ScfaPosixClient.cmake: scfa_client_imaging): DirectXTex brings that adapter, and the
// two can't meet in one file.

#include <wsl/winadapter.h>
