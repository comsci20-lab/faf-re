// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <atomic>
#include <cstddef>
#include <new>

#include "platform/PlatformDefines.h"

namespace moho
{
  class MemoryPool;

  extern bool sim_TypePools;

  /**
   * Added in our engine implementation (`sim_TypePools`, 64-bit): one dense pool of cache-line-aligned blocks per
   * class, so the objects of one class sit together instead of between every other allocation of their size. The walks
   * that visit one class's objects (a task stage's tasks, a unit's commands, the effects, the decals, the collision
   * primitives) then read lines and pages that hold nothing else.
   *
   * The switch is read once per class, at its first allocation, and every block is freed the way it was allocated (a
   * block the pool does not own goes back to the global allocator). A derived class of another size than the pooled
   * class uses the global allocator.
   */
  class CTypePool
  {
  public:
    explicit CTypePool(std::size_t blockSize) noexcept;

    [[nodiscard]] void* Allocate(std::size_t size);
    void Free(void* block) noexcept;

  private:
    std::atomic_flag mLock = ATOMIC_FLAG_INIT; // the UI thread and the sim thread may both create objects of a class
    MemoryPool* mPool = nullptr;               // never freed: objects of static owners die after every destructor
    int mState = -1;                           // -1 not decided, 0 off, 1 on
    std::size_t mBlockSize = 0u;
  };
} // namespace moho

#if SCFA_ARCH_64BIT
/// Gives `Type` its own CTypePool (see above). Put it in the class's public section.
#define SCFA_TYPE_POOLED(Type)                                                                                         \
  static ::moho::CTypePool& TypePool() noexcept                                                                        \
  {                                                                                                                    \
    static ::moho::CTypePool sPool(sizeof(Type));                                                                      \
    return sPool;                                                                                                      \
  }                                                                                                                    \
  static void* operator new(std::size_t size)                                                                          \
  {                                                                                                                    \
    return TypePool().Allocate(size);                                                                                  \
  }                                                                                                                    \
  static void* operator new(std::size_t size, const std::nothrow_t&) noexcept                                          \
  {                                                                                                                    \
    try {                                                                                                              \
      return TypePool().Allocate(size);                                                                                \
    } catch (...) {                                                                                                    \
      return nullptr;                                                                                                  \
    }                                                                                                                  \
  }                                                                                                                    \
  static void* operator new(std::size_t, void* where) noexcept                                                         \
  {                                                                                                                    \
    return where;                                                                                                      \
  }                                                                                                                    \
  static void operator delete(void* block) noexcept                                                                    \
  {                                                                                                                    \
    TypePool().Free(block);                                                                                            \
  }                                                                                                                    \
  static void operator delete(void* block, const std::nothrow_t&) noexcept                                             \
  {                                                                                                                    \
    TypePool().Free(block);                                                                                            \
  }                                                                                                                    \
  static void operator delete(void*, void*) noexcept {}
#else
#define SCFA_TYPE_POOLED(Type)
#endif
