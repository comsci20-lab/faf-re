// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/misc/ThreadSafeCountedObject.h"

namespace moho
{
  /**
   * Defaulted destructor body — compiler emits a 2-insn vtable-set + retn and a
   * separate scalar-deleting thunk.
   */
  ThreadSafeCountedObject::~ThreadSafeCountedObject() = default;
} // namespace moho
