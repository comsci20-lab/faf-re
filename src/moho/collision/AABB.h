#pragma once

#include "Wm3AxisAlignedBox3.h"

namespace moho
{
  using AABB = Wm3::AxisAlignedBox3f;
  FAF_LAYOUT_ASSERT(sizeof(AABB) == 0x18, "moho::AABB size must be 0x18");
} // namespace moho
