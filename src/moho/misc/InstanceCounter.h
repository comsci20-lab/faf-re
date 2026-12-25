// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#if defined(_MSC_VER)
#include <intrin.h>
#endif
#include <typeinfo>

#include "legacy/containers/String.h"
#include "moho/misc/StatItem.h"
#include "moho/misc/Stats.h"
#include "platform/Interlocked.h"

namespace moho
{
  /**
   * Live-instance count of `T`, kept in the engine stat
   * `"Instance Counts_" + typeid(T).name()` (underscores dropped).
   *
   * A counted class lists `InstanceCounter<Self>` as its last base (thirty
   * classes, among them `Entity`, `CAiBrain` and `CTask`). It is empty, so it
   * takes no bytes when it follows a non-empty
   * base. Its constructor and destructor are the whole mechanism: every
   * counted class's constructors add one and its destructor takes one away,
   * and the class bodies never mention the stat.
   *
   * This tree used to give the template a `static std::atomic<int> s_count`
   * that nothing read, and hand-wrote the real stat update into roughly ninety
   * constructor and destructor bodies, next to thirty-one copies of
   * `GetStatItem`. All of that is this one template now (2026-09-24).
   */
  template <class T>
  class InstanceCounter
  {
  public:
    /**
     * `lock xadd` of +1 into the stat's integer value, then returns `this`. Every counted class inlines this
     * into its own constructors; the out-of-line copies above have no callers.
     */
    InstanceCounter() noexcept
    {
      (void)GetStatItem()->AddPrimaryBits(1);
    }

    /**
     * Copies count as a new live instance; the destructor will take them away.
     */
    InstanceCounter(
      const InstanceCounter&
    ) noexcept
      : InstanceCounter()
    {}

    InstanceCounter& operator=(const InstanceCounter&) noexcept = default;

    /**
     * `lock xadd` of -1 into the stat's integer value. Inlined into every counted class's destructor ahead of its other
     * bases' destructors; the two out-of-line copies above have no callers.
     */
    ~InstanceCounter() noexcept
    {
      (void)GetStatItem()->AddPrimaryBits(-1);
    }

    /**
     * On first use builds `"Instance Counts_"` plus `typeid(T).name()` with every `_` dropped, asks `GetEngineStats()`
     * for that item, creating it, and caches it in a per-`T` static.
     */
    [[nodiscard]] static StatItem* GetStatItem()
    {
      static StatItem* sStatItem = nullptr;
      if (sStatItem == nullptr) {
        fa::string statPath("Instance Counts_");
        for (const char* name = typeid(T).name(); *name != '\0'; ++name) {
          if (*name != '_') {
            (void)statPath.append(1u, *name);
          }
        }
        sStatItem = GetEngineStats()->GetItem(statPath.c_str(), true);
      }
      return sStatItem;
    }
  };
} // namespace moho
