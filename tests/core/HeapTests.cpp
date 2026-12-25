// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// scfa/core/utils/Global: the engine allocator's public edges. The memory hook sees every allocation and free that
// goes through the engine's operator new / delete, GetHeapInfo reports the live heap, and Die hands its formatted
// message to the die handler. The hook records only on the test's own thread while a test arms it, into a fixed
// array, so it never allocates itself.

#include "scfa/core/utils/Global.h"

#include <gtest/gtest.h>

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>

namespace
{
  struct HookCall
  {
    int op;
    int size;
    void* ptr;
  };

  thread_local bool tArmed = false;
  thread_local int tCount = 0;
  thread_local HookCall tCalls[64];

  void RecordingHook(
    const int op,
    const int size,
    ...
  )
  {
    if (!tArmed || tCount >= 64) {
      return;
    }
    va_list va;
    va_start(va, size);
    void* const ptr = va_arg(va, void*);
    va_end(va);
    tCalls[tCount++] = HookCall{op, size, ptr};
  }

  /** Arms the hook for one scope and removes it afterwards, so other tests run without it. */
  struct ArmedHook
  {
    ArmedHook()
    {
      tCount = 0;
      scfa::SetMemHook(&RecordingHook);
      tArmed = true;
    }
    ~ArmedHook()
    {
      tArmed = false;
      scfa::SetMemHook(nullptr);
    }
  };

  const HookCall* FindCall(
    const int op,
    const void* ptr
  )
  {
    for (int i = 0; i < tCount; ++i) {
      if (tCalls[i].op == op && tCalls[i].ptr == ptr) {
        return &tCalls[i];
      }
    }
    return nullptr;
  }

  void ThrowingDieHandler(
    const char* message
  )
  {
    throw std::runtime_error(message);
  }

  /** Reads the byte at <offset>, which the optimizer cannot leave out. */
  char ReadAt(
    const char* const block,
    const std::size_t offset
  )
  {
    return *const_cast<const volatile char*>(block + offset);
  }

  /** Whether AddressSanitizer looks at each read and write of this program. */
#if defined(__SANITIZE_ADDRESS__)
  constexpr bool kWatched = true;
#elifdef __has_feature
#if __has_feature(address_sanitizer)
  constexpr bool kWatched = true;
#else
  constexpr bool kWatched = false;
#endif
#else
  constexpr bool kWatched = false;
#endif
} // namespace

// The builds with AddressSanitizer are worth something only while they see the engine's own blocks. On Windows they do
// so by the row engine-blocks of cmake/settings/diagnose.cmake (https://github.com/Draiget/scfa-re/issues/903).
TEST(
  Heap,
  AFaultInAnEngineBlockIsSeen
)
{
  if (!kWatched) {
    GTEST_SKIP() << "only a build with AddressSanitizer looks at each read";
  }
  for (const std::size_t size : {std::size_t{24}, std::size_t{1} << 20}) {
    char* block = nullptr;
    {
      ArmedHook hook;
      block = static_cast<char*>(::operator new(size));
    }
    EXPECT_NE(FindCall(0, block), nullptr) << "the engine did not give this block";
    EXPECT_DEATH(static_cast<void>(ReadAt(block, size)), "heap-buffer-overflow");
    ::operator delete(block);
    EXPECT_DEATH(static_cast<void>(ReadAt(block, 0)), "heap-use-after-free");
  }
}

// Units take blocks that begin at a cache line (sim_UnitLineAlign, src/moho/unit/core/Unit.h). They come from C++'s
// library and not from the engine. Bytes that only fill up to the line are no fault to AddressSanitizer everywhere, so
// this reads after the delete.
TEST(
  Heap,
  AFaultInAnAlignedBlockIsSeen
)
{
  if (!kWatched) {
    GTEST_SKIP() << "only a build with AddressSanitizer looks at each read";
  }
  constexpr std::align_val_t kLine{64};
  constexpr std::size_t kSize = 1024;
  char* const block = static_cast<char*>(::operator new(kSize, kLine));
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(block) % 64, 0u);
  ::operator delete(block, kSize, kLine);
  EXPECT_DEATH(static_cast<void>(ReadAt(block, 512)), "heap-use-after-free");
}

// Allocations report (0, requested size, block); frees report (1, size, block), where the size is the block's on
// x86 and 0 on x64 (the x64 free path has no size to hand over).
TEST(
  Heap,
  MemHookSeesAllocationsAndFrees
)
{
#if __has_feature(thread_sanitizer)
  GTEST_SKIP() << "cannot work here: ThreadSanitizer brings its own new and delete (src/scfa/core/utils/Global.cpp)";
#endif
  void* small = nullptr;
  void* large = nullptr;
  {
    ArmedHook hook;
    small = ::operator new(24);
    large = ::operator new(1u << 20);
    ::operator delete(small);
    ::operator delete(large);
  }

  const HookCall* const smallNew = FindCall(0, small);
  ASSERT_NE(smallNew, nullptr);
  EXPECT_EQ(smallNew->size, 24);
  const HookCall* const largeNew = FindCall(0, large);
  ASSERT_NE(largeNew, nullptr);
  EXPECT_EQ(largeNew->size, 1 << 20);
  EXPECT_NE(FindCall(1, small), nullptr);
  EXPECT_NE(FindCall(1, large), nullptr);

  // Removed again: nothing more is recorded.
  const int before = tCount;
  tArmed = true;
  delete new int(5);
  tArmed = false;
  EXPECT_EQ(tCount, before);
}

TEST(
  Heap,
  HeapInfoCountsALiveMegabyte
)
{
#if __has_feature(thread_sanitizer)
  GTEST_SKIP() << "cannot work here: ThreadSanitizer brings its own new and delete (src/scfa/core/utils/Global.cpp)";
#endif
  scfa::GetHeapInfo(nullptr); // ignored

  scfa::HeapStats before{};
  scfa::GetHeapInfo(&before);
  EXPECT_GE(before.committed, before.inUse);
  EXPECT_GE(before.reserved, before.committed);

  // Scalar operator new, the path the memory hook test proves goes through the engine allocator on every platform.
  constexpr std::size_t kBytes = 4u << 20;
  auto* const block = static_cast<char*>(::operator new(kBytes));
  block[kBytes - 1] = 1;
  scfa::HeapStats during{};
  scfa::GetHeapInfo(&during);
  EXPECT_GE(during.inUse + during.inSmallBlocks, before.inUse + before.inSmallBlocks + kBytes / 2)
    << "a live 4 MB block shows in the counters";
  ::operator delete(block);

  scfa::HeapStats after{};
  scfa::GetHeapInfo(&after);
  EXPECT_LT(after.inUse + after.inSmallBlocks, during.inUse + during.inSmallBlocks);
}

TEST(
  Heap,
  DieFormatsItsMessageForTheDieHandler
)
{
  const scfa::die_handler_t previous = scfa::SetDieHandler(&ThrowingDieHandler);
  try {
    scfa::Die("fatal %s %d", "code", 7);
    ADD_FAILURE() << "Die returned";
  } catch (const std::runtime_error& error) {
    EXPECT_STREQ(error.what(), "fatal code 7");
  }
  EXPECT_EQ(scfa::SetDieHandler(previous), &ThrowingDieHandler) << "SetDieHandler returns the handler it replaces";
}
