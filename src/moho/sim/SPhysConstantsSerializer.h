// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/sim/SPhysConstants.h"

namespace moho
{
  struct SPhysConstantsSerializer : scfa::SerSaveLoadHelper<SPhysConstants>
  {};
} // namespace moho
