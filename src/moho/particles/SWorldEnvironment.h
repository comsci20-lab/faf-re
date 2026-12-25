// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "moho/render/environment/EnvironmentModel.h"

namespace moho
{
  /**
   * Added in our engine implementation: what the sim's scripts ask of the map environment, as the sim sends it to the
   * renderer with every tick once they asked anything (docs/modding/MAP_ENVIRONMENT.md). Visual only: nothing in the
   * simulation reads it. `serial` changes when the scripts asked something new.
   */
  struct SWorldEnvironment
  {
    environment::Spec spec;
    std::uint32_t serial = 0;
  };
} // namespace moho
