// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/IAiCommandDispatch.h"

using namespace moho;

scfa::RType* IAiCommandDispatch::sType = nullptr;

/**
 * Initializes one AI-command-dispatch base object with interface vtable ownership. Neither had a caller, now annotated
 * on the template in `moho/misc/Listener.h` beside its five sibling instantiations.
 */
IAiCommandDispatch::IAiCommandDispatch() = default;

IAiCommandDispatch::~IAiCommandDispatch() = default;
