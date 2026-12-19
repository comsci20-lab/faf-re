// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "SharedPtrUtils.h"

namespace scfa
{
  namespace
  {
    [[noreturn]] void ThrowBadPointerForNullPushBack()
    {
      throw BadPointer();
    }
  } // namespace

  /**
   * Validates one ptr-container `push_back` input pointer and throws
   * `scfa::BadPointer` when the pointer is null.
   */
  void EnsurePtrContainerPushBackInputNotNull(
    const void* const inputPointer
  )
  {
    if (inputPointer == nullptr) {
      ThrowBadPointerForNullPushBack();
    }
  }
} // namespace scfa
