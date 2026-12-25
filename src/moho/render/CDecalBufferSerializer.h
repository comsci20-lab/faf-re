// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace scfa
{
  struct SerHelperBase;
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class CDecalBuffer;

  /**
   * Writes every live `CDecalHandle` in the intrusive handle list as an owned
   * tracked pointer, then a terminating null owned-pointer sentinel.
   */
  void WriteDecalHandles(const CDecalBuffer* buf, scfa::WriteArchive* ar);

} // namespace moho
