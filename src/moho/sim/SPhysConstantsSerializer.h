// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/sim/SPhysConstants.h"

namespace moho
{
  struct SPhysConstantsSerializer : scfa::SerSaveLoadHelper<SPhysConstants>
  {};
} // namespace moho
