// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <atomic>
#include <type_traits>

#include "platform/PlatformDefines.h"

namespace moho
{
  /** Added in our engine implementation: a field the sim thread writes while a sim worker may read it. */
  template <class T>
  [[nodiscard]] inline T SIM_SharedRead(
    const T& field
  ) noexcept
  {
    static_assert(std::is_trivially_copyable_v<T>);
#if SCFA_ARCH_64BIT
    return std::atomic_ref<T>(const_cast<T&>(field)).load(std::memory_order_relaxed);
#else
    return field;
#endif
  }

  template <class T>
  inline void SIM_SharedWrite(
    T& field,
    const std::type_identity_t<T> value // not deduced: `field | 1ull` is unsigned long long where T is unsigned long
  ) noexcept
  {
    static_assert(std::is_trivially_copyable_v<T>);
#if SCFA_ARCH_64BIT
    std::atomic_ref<T>(field).store(value, std::memory_order_relaxed);
#else
    field = value;
#endif
  }
} // namespace moho
