// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "legacy/containers/String.h"

namespace moho
{
  namespace console
  {

    [[nodiscard]] bool SimDebugCheatsEnabled();
    [[nodiscard]] bool SimReportCheatsEnabled();

    [[nodiscard]] int PlatformGetCallStack(std::uintptr_t* outFrames, unsigned int maxFrames);
    void PlatformFormatCallstack(fa::string* outText, int frameCount, const std::uintptr_t* frames);

    [[nodiscard]] bool RenderFogOfWarEnabled();
  } // namespace console
} // namespace moho
