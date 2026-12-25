// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CountedObject.h"
#include "platform/Interlocked.h"

#include <intrin.h>

namespace moho
{
  /**
   * Initializes the base counted-object lanes and clears reference count.
   */
  CountedObject::CountedObject() noexcept
    : mRefCount(0)
  {}

  /**
   * Resets this object's vtable to `CountedObject` and optionally deletes `this`.
   */
  CountedObject::~CountedObject() = default;

  void CountedObject::AddReference() noexcept
  {
    ++mRefCount;
  }

  void CountedObject::AddReferenceAtomic() noexcept
  {
    (void)platform::AtomicAdd(&mRefCount, 1);
  }

  [[nodiscard]] bool CountedObject::ReleaseReference() noexcept
  {
    --mRefCount;
    if (mRefCount != 0) {
      return false;
    }

    delete this;
    return true;
  }

  [[nodiscard]] bool CountedObject::ReleaseReferenceAtomic() noexcept
  {
    const std::int32_t previous = platform::AtomicAdd(&mRefCount, -1);
    if (previous != 1) {
      return false;
    }

    delete this;
    return true;
  }
} // namespace moho
