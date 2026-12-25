// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// For cmake/ScfaTrySettings.cmake: a file with a static initializer and a name that other files see.
#include "Start.h"
#include "platform/PlatformDefines.h"
#include "scfa/core/reflection/StaticInitPhase.h"

const Started* volatile gStarted = nullptr;

namespace
{
  struct First final : Started
  {
    First()
    {
      gStarted = this;
    }
    int Number() const override
    {
      return 1;
    }
  };

  const First first;

  int EarlyInFirst()
  {
    gStarted = nullptr;
    return 1;
  }
} // namespace

SCFA_PREREGISTER_INIT(
  First,
  EarlyInFirst
) // runs before both objects above

#if defined(__APPLE__) // there the two files become a program
int main()
{
  return gStarted->Number();
}
#endif
