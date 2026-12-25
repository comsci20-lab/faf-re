// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "moho/containers/BVIntSet.h"

namespace moho
{
  struct BVIntSetSerializer : scfa::SerSaveLoadHelper<BVIntSet>
  {};

  /**
   * Forces this translation unit's global `BVIntSetSerializer` instance to link into the reflection bootstrap sequence
   * ahead of default-segment consumers that query BVIntSet RTTI during static initialization.
   */
  void register_BVIntSetSerializer();
} // namespace moho
