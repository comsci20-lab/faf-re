// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/ai/IAiBuilder.h"

namespace moho
{
  /**
   * Legacy compatibility alias.
   *
   * Keep this alias for include/source compatibility while using the
   * engine-native IAiBuilder interface.
   */
  using CAiTransportCommandOps = IAiBuilder;
} // namespace moho
