// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation (issues #255, #407): the shell's root class. No run-time
// class information: the game code doesn't use it. See defs.h.

#include "platform/shell/defs.h"

class ShellObject
{
public:
  ShellObject() = default;
  virtual ~ShellObject() = default;
};
