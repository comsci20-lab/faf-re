// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  /**
   * Historically forced construction of the (then lazily-constructed) `SSiloBuildInfoSerializer` singleton from an
   * explicit registration sequence.
   */
  int register_SSiloBuildInfoSerializer();

  /**
   * Historically forced construction of the (then lazily-constructed) `CAiSiloBuildImplSerializer` singleton from an
   * explicit registration sequence.
   */
  int register_CAiSiloBuildImplSerializer();
} // namespace moho
