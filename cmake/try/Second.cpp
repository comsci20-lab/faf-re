// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// For cmake/ScfaTrySettings.cmake: a file with a static initializer and a class table, but no name that other files
// see, as the files that only register something are.
#include "Start.h"
#include "platform/PlatformDefines.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  struct Second final : Started
  {
    Second()
    {
      gStarted = this;
    }
    int Number() const override
    {
      return 2;
    }
  };

  const Second second;

  int EarlyInSecond()
  {
    gStarted = nullptr;
    return 2;
  }
} // namespace

SCFA_PREREGISTER_INIT(
  Second,
  EarlyInSecond
) // runs before both objects above
