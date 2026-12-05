#pragma once

#include <cstddef>
#include <new>

#include "platform/PlatformDefines.h"

namespace moho
{
  /// Engine addition: whether a new unit places its parts in the block behind it (64-bit builds).
  extern bool sim_UnitParts;

  /**
   * Engine addition (`sim_UnitParts`, 64-bit): the parts a unit always uses (intel manager, intel handles, motion,
   * command queue) come from a block allocated with the unit, right behind it, so going from the unit to a part lands
   * next to memory already loaded. While a `CScope` is open on a thread, the classes marked FAF_PART_SLAB_ALLOCATED
   * take their memory from it; every other time, and once it is full, from the heap. Each block carries a small header
   * saying which, so `Free` gives heap blocks back and leaves the others to the unit's own release. Nothing reads the
   * addresses, so where a part lives changes no result.
   */
  class CPartSlab
  {
  public:
    [[nodiscard]] static void* Allocate(std::size_t size);
    static void Free(void* block) noexcept;

    class CScope
    {
    public:
      /// Opens `[next, end)` (null: none) on this thread; the scope's end writes the cursor back to `next`.
      CScope(char*& next, char* end) noexcept;
      ~CScope();
      CScope(const CScope&) = delete;
      CScope& operator=(const CScope&) = delete;

    private:
      char*& mNext;
      char* mOuterNext;
      char* mOuterEnd;
    };
  };
} // namespace moho

#if FAFRE_ARCH_64BIT
#define FAF_PART_SLAB_ALLOCATED                                                                                        \
  static void* operator new(std::size_t size)                                                                          \
  {                                                                                                                    \
    return ::moho::CPartSlab::Allocate(size);                                                                          \
  }                                                                                                                    \
  static void* operator new(std::size_t size, const std::nothrow_t&) noexcept                                          \
  {                                                                                                                    \
    try {                                                                                                              \
      return ::moho::CPartSlab::Allocate(size);                                                                        \
    } catch (...) {                                                                                                    \
      return nullptr;                                                                                                  \
    }                                                                                                                  \
  }                                                                                                                    \
  static void operator delete(void* block) noexcept                                                                    \
  {                                                                                                                    \
    ::moho::CPartSlab::Free(block);                                                                                    \
  }                                                                                                                    \
  static void operator delete(void* block, const std::nothrow_t&) noexcept                                             \
  {                                                                                                                    \
    ::moho::CPartSlab::Free(block);                                                                                    \
  }                                                                                                                    \
  /* placement new stays visible next to the class's own */                                                            \
  static void* operator new(std::size_t, void* where) noexcept                                                         \
  {                                                                                                                    \
    return where;                                                                                                      \
  }                                                                                                                    \
  static void operator delete(void*, void*) noexcept {}
#define FAF_PART_SLAB_FREE(block) ::moho::CPartSlab::Free(block)
#else
#define FAF_PART_SLAB_ALLOCATED
#define FAF_PART_SLAB_FREE(block) ::operator delete(block)
#endif
