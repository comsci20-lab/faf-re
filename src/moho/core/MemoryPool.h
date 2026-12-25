// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "platform/PlatformDefines.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace moho
{
  /// Added in our engine implementation: a fixed-size block allocator with a free list, growing by whole chunks
  /// (used by EntityPool).
  class MemoryPool
  {
  public:
    MemoryPool() = delete;
    ~MemoryPool();

    MemoryPool(std::size_t blockSize, std::size_t nextCapacity);

    MemoryPool(const MemoryPool&) = delete;
    MemoryPool& operator=(const MemoryPool&) = delete;
    MemoryPool(MemoryPool&& other) noexcept;
    MemoryPool& operator=(MemoryPool&& other) noexcept;

    size_t GetBlockSize() const;

    void* Allocate();
    void Deallocate(void* ptr) noexcept;

    bool Owns(
      const void* ptr
    ) const noexcept
    {
      if (!ptr)
        return false;
      const char* p = static_cast<const char*>(ptr);
      for (const void* chunk : m_chunks) {
        const char* start = FirstBlock(const_cast<void*>(chunk));
        const char* end = start + (Stride() * m_nextCapacity);

        if (p >= start && p < end) {
          return true;
        }
      }
      return false;
    }

  private:
    void* AllocateChunk(size_t capacity);

    /// Blocks start on a cache line in 64-bit builds, so an object's lines are the ones its layout says. x86 keeps
    /// the blocks side by side.
#if SCFA_ARCH_64BIT
    static constexpr std::size_t kBlockAlignment = 64u;
    static constexpr std::size_t kChunkSlack = kBlockAlignment;
#else
    static constexpr std::size_t kBlockAlignment = 1u;
    static constexpr std::size_t kChunkSlack = 0u;
#endif
    [[nodiscard]] std::size_t Stride() const noexcept;
    [[nodiscard]] static char* FirstBlock(void* chunk) noexcept;

  private:
    struct FreeNode
    {
      FreeNode* next;
    };

    std::size_t m_blockSize;
    std::size_t m_nextCapacity;
    FreeNode* m_freeList;
    std::vector<void*> m_chunks;
  };

  class MultiMemoryPool
  {
  public:
    MultiMemoryPool() = default;
    MultiMemoryPool(std::size_t intialCapacity);

    MultiMemoryPool(MultiMemoryPool&&) = default;
    MultiMemoryPool& operator=(MultiMemoryPool&&) = default;
    MultiMemoryPool(const MultiMemoryPool&) = delete;
    MultiMemoryPool& operator=(const MultiMemoryPool&) = delete;

    void AddPool(
      std::size_t blockSize,
      std::size_t nextCapacity
    )
    {
      m_pools.emplace_back(blockSize, nextCapacity);
    }

    /// True when a pool hands out blocks of exactly `size` bytes.
    bool Has(
      std::size_t size
    ) const noexcept
    {
      for (const auto& pool : m_pools) {
        if (pool.GetBlockSize() == size) {
          return true;
        }
      }
      return false;
    }

    void* Allocate(
      std::size_t size
    )
    {
      for (auto& pool : m_pools) {
        if (pool.GetBlockSize() == size) {
          return pool.Allocate();
        }
      }
      throw std::bad_alloc();
    }

    void Deallocate(
      void* ptr,
      std::size_t size
    )
    {
      if (ptr == nullptr) {
        return;
      }

      for (auto& pool : m_pools) {
        if (pool.GetBlockSize() == size) {
          pool.Deallocate(ptr);
          return;
        }
      }

      std::abort();
    }

    void Deallocate(
      void* ptr
    )
    {
      if (ptr == nullptr) {
        return;
      }

      for (auto& pool : m_pools) {
        if (pool.Owns(ptr)) {
          pool.Deallocate(ptr);
          return;
        }
      }

      std::abort();
    }

  private:
    std::vector<MemoryPool> m_pools;
  };

} // namespace moho