// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "MemoryPool.h"
#include <stdexcept>

namespace moho
{
  MemoryPool::MemoryPool(
    std::size_t blockSize,
    std::size_t nextCapacity
  )
    : m_blockSize{blockSize}
    , m_nextCapacity{nextCapacity}
    , m_freeList{nullptr}
    , m_chunks{}
  {}

  MemoryPool::MemoryPool(
    MemoryPool&& other
  ) noexcept
    : m_blockSize(other.m_blockSize)
    , m_nextCapacity(other.m_nextCapacity)
    , m_freeList(other.m_freeList)
    , m_chunks(std::move(other.m_chunks))
  {
    other.m_freeList = nullptr;
    other.m_blockSize = 0;
    other.m_nextCapacity = 0;
  }

  MemoryPool& MemoryPool::operator=(
    MemoryPool&& other
  ) noexcept
  {
    if (this != &other) {
      for (void* chunk : m_chunks) {
        std::free(chunk);
      }
      m_blockSize = other.m_blockSize;
      m_nextCapacity = other.m_nextCapacity;
      m_freeList = other.m_freeList;
      m_chunks = std::move(other.m_chunks);

      other.m_freeList = nullptr;
      other.m_blockSize = 0;
      other.m_nextCapacity = 0;
    }
    return *this;
  }

  MemoryPool::~MemoryPool()
  {
    for (void* p : m_chunks) {
      std::free(p);
    }
  }

  size_t MemoryPool::GetBlockSize() const
  {
    return m_blockSize;
  }

  void* MemoryPool::Allocate()
  {
    if (m_freeList == nullptr) {
      if (AllocateChunk(m_nextCapacity) == nullptr) {
        return nullptr;
      }
    }
    FreeNode* node = m_freeList;
    m_freeList = node->next;
    return static_cast<void*>(node);
  }
  void MemoryPool::Deallocate(
    void* ptr
  ) noexcept
  {
    if (ptr == nullptr) {
      return;
    }
    FreeNode* node = static_cast<FreeNode*>(ptr);
    node->next = m_freeList;
    m_freeList = node;
  }
  void* MemoryPool::AllocateChunk(
    size_t capacity
  )
  {
    // Changed in our engine implementation (issue #1415): the place in the list first, and a refusal of it is null too.
    // The callers hold a lock, and a game that ended here would leave the other threads waiting for it.
    if (m_chunks.size() == m_chunks.capacity()) {
      const scfa::WithRefusalRule throwing{scfa::RefusalRule()};
      try {
        m_chunks.reserve(std::max<std::size_t>(8u, 2u * m_chunks.size()));
      } catch (const std::bad_alloc&) {
        return nullptr;
      }
    }
    void* chunk = std::malloc(Stride() * capacity + kChunkSlack);
    if (chunk == nullptr) {
      return nullptr;
    }
    m_chunks.insert(std::upper_bound(m_chunks.begin(), m_chunks.end(), chunk, std::less<const void*>{}), chunk);

    char* current_block = FirstBlock(chunk);
    for (std::size_t i = 0; i < capacity; ++i) {
      FreeNode* node = reinterpret_cast<FreeNode*>(current_block);
      node->next = m_freeList;
      m_freeList = node;
      current_block += Stride();
    }

    return chunk;
  }

  std::size_t MemoryPool::Stride() const noexcept
  {
    return (m_blockSize + kBlockAlignment - 1u) / kBlockAlignment * kBlockAlignment;
  }

  char* MemoryPool::FirstBlock(
    void* const chunk
  ) noexcept
  {
    const std::uintptr_t address = reinterpret_cast<std::uintptr_t>(chunk);
    return static_cast<char*>(chunk) + (kBlockAlignment - address % kBlockAlignment) % kBlockAlignment;
  }

  MultiMemoryPool::MultiMemoryPool(
    std::size_t intialCapacity
  )
  {
    m_pools.reserve(intialCapacity);
  }
} // namespace moho