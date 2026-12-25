// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/core/PartSlab.h"

#include <cstdint>
#include <cstring>

#include "moho/console/CConCommand.h"

namespace moho
{
  bool sim_UnitParts = true;
  TConVar<bool> gTConVar_sim_UnitParts(
    "sim_UnitParts",
    "A new unit places its intel manager, motion and command queue in a block right behind it (64-bit builds; same "
    "results).",
    &sim_UnitParts
  );

  namespace
  {
    constexpr std::size_t kHeader = 16u;
    constexpr std::uint64_t kInSlab = 0x4241'4C53'5452'4150ull; // "PARTSLAB"
    constexpr std::uint64_t kOnHeap = 0x5041'4548'5452'4150ull; // "PARTHEAP"
    // The open scope's cursor (the owner's own, so every allocation moves it at once: a scope skipped by a longjmp
    // leaves no stale copy to hand the same memory out twice) and the end of its block.
    thread_local char** tCursor = nullptr;
    thread_local char* tEnd = nullptr;
  } // namespace

  void* CPartSlab::Allocate(
    const std::size_t size
  )
  {
    const std::size_t need = (size + kHeader + 15u) & ~std::size_t{15u};
    if (tCursor != nullptr && *tCursor != nullptr && static_cast<std::size_t>(tEnd - *tCursor) >= need) {
      char* const header = *tCursor;
      *tCursor += need;
      std::memcpy(header, &kInSlab, sizeof(kInSlab));
      return header + kHeader;
    }
    char* const header = static_cast<char*>(::operator new(size + kHeader));
    std::memcpy(header, &kOnHeap, sizeof(kOnHeap));
    return header + kHeader;
  }

  void CPartSlab::ResetThread() noexcept
  {
    tCursor = nullptr;
    tEnd = nullptr;
  }

  void CPartSlab::ForgetCursor(
    char** const cursor
  ) noexcept
  {
    if (tCursor == cursor) {
      ResetThread();
    }
  }

  void CPartSlab::Free(
    void* const block
  ) noexcept
  {
    if (block == nullptr) {
      return;
    }
    char* const header = static_cast<char*>(block) - kHeader;
    std::uint64_t tag = 0u;
    std::memcpy(&tag, header, sizeof(tag));
    if (tag == kOnHeap) {
      ::operator delete(header);
    }
    // kInSlab: the memory goes back with the unit's own block
  }

  CPartSlab::CScope::CScope(
    char*& next,
    char* const end
  ) noexcept
    : mOuterCursor(tCursor)
    , mOuterEnd(tEnd)
  {
    tCursor = next != nullptr ? &next : nullptr;
    tEnd = next != nullptr ? end : nullptr;
  }

  CPartSlab::CScope::~CScope()
  {
    tCursor = mOuterCursor;
    tEnd = mOuterEnd;
  }
} // namespace moho
