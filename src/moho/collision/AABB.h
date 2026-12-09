// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include "Wm3AxisAlignedBox3.h"

namespace moho
{
  using AABB = Wm3::AxisAlignedBox3f;
  SCFA_LAYOUT_ASSERT(sizeof(AABB) == 0x18, "moho::AABB size must be 0x18");
} // namespace moho
