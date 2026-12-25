// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: see UiRasterCache.h.

#include "moho/ui/UiRasterCache.h"

#include <cstring>

namespace moho
{
  namespace
  {
    constexpr std::uint32_t kSeenWithin = 8u;     // passes: a piece seen again this soon looks the same frame to frame
    constexpr std::uint32_t kThrashWithin = 240u; // a second start-over this soon: the pieces don't fit together
    constexpr std::uint32_t kRestAfterThrash = 1800u; // and new pieces are drawn directly this long

    // Shelf heights: steps of about 1.5x, so a few shelves serve every height and a piece wastes at most a third.
    int ShelfHeight(
      const int h
    )
    {
      int step = 8;
      while (step < h) {
        step = (step * 3 / 2 + 7) / 8 * 8;
      }
      return step;
    }
  } // namespace

  std::uint32_t UiRasterCache::NextEpoch()
  {
    static std::uint32_t sEpoch = 0u; // the UI draws on one thread
    return ++sEpoch;
  }

  std::size_t UiRasterCache::KeyHash::operator()(
    const std::string_view key
  ) const noexcept
  {
    // eight bytes a step, each mixed in by a multiply and a shift; the tail packed into one last word
    constexpr std::uint64_t kMul = 0xFF51AFD7ED558CCDull;
    std::uint64_t h = 0x9E3779B97F4A7C15ull ^ key.size();
    const char* at = key.data();
    std::size_t left = key.size();
    for (; left >= 8u; left -= 8u, at += 8) {
      std::uint64_t word = 0u;
      std::memcpy(&word, at, 8u);
      h = (h ^ word) * kMul;
      h ^= h >> 32;
    }
    if (left > 0u) {
      std::uint64_t word = 0u;
      std::memcpy(&word, at, left);
      h = (h ^ word) * kMul;
      h ^= h >> 32;
    }
    h ^= h >> 29;
    h *= 0xC4CEB9FE1A85EC53ull;
    h ^= h >> 32;
    return static_cast<std::size_t>(h);
  }

  bool UiRasterCache::Find(
    const std::string_view key,
    const int w,
    const int h,
    Slot& slot,
    bool& queue,
    Ticket* const ticket
  )
  {
    queue = false;
    if (!Fits(w, h)) {
      return false;
    }
    auto found = mEntries.find(key);
    if (found == mEntries.end()) {
      Entry entry;
      entry.lastSeen = mFrame;
      entry.slot.w = w;
      entry.slot.h = h;
      GiveHandle(mEntries.emplace(std::string(key), entry).first->second);
      return false;
    }
    Entry& entry = found->second;
    if (entry.lastSeen != mFrame) {
      entry.seenBefore = entry.lastSeen;
      entry.lastSeen = mFrame;
    }
    if (entry.ready) {
      slot = entry.slot;
      if (ticket != nullptr) {
        ticket->handle = entry.handle;
        ticket->serial = mHandles[entry.handle].serial;
        ticket->epoch = mEpoch;
      }
      return true;
    }
    queue = !entry.queued && entry.seenBefore != 0u && mFrame - entry.seenBefore <= kSeenWithin &&
      (mPlaceWhileResting || mFrame >= mRestUntil);
    return false;
  }

  bool UiRasterCache::Touch(
    const Ticket& ticket
  )
  {
    if (ticket.serial == 0u || ticket.epoch != mEpoch || ticket.handle >= mHandles.size()) {
      return false;
    }
    const Handle& handle = mHandles[ticket.handle];
    if (handle.serial != ticket.serial || handle.entry == nullptr) {
      return false; // its piece was forgotten
    }
    Entry& entry = *handle.entry;
    if (entry.lastSeen != mFrame) {
      entry.seenBefore = entry.lastSeen;
      entry.lastSeen = mFrame;
    }
    return entry.ready;
  }

  void UiRasterCache::QueueDraw(
    const std::string_view key,
    const std::uint32_t payload
  )
  {
    const auto found = mEntries.find(key);
    if (found == mEntries.end() || found->second.queued) {
      return;
    }
    found->second.queued = true;
    mQueuedKeys.emplace_back(key);
    Queued queued;
    queued.slot.w = found->second.slot.w;
    queued.slot.h = found->second.slot.h;
    queued.payload = payload;
    mQueued.push_back(queued);
  }

  bool UiRasterCache::Allocate(
    const int w,
    const int h,
    Slot& slot
  )
  {
    // one texel of gap right of and below each piece (and the texture's first row and column), so filtering at a
    // piece's edge never reads its neighbour
    const int cellW = w + 1;
    const int cellH = ShelfHeight(h + 1);
    for (Shelf& shelf : mShelves) {
      if (shelf.h == cellH && shelf.x + cellW <= mSide) {
        slot.x = shelf.x;
        slot.y = shelf.y;
        shelf.x += cellW;
        return true;
      }
    }
    const int top = mShelves.empty() ? 1 : mNextShelfY;
    if (top + cellH > mSide || 1 + cellW > mSide) {
      return false;
    }
    mShelves.push_back(Shelf{top, cellH, 1 + cellW});
    mNextShelfY = top + cellH;
    slot.x = 1;
    slot.y = top;
    return true;
  }

  const std::vector<UiRasterCache::Queued>& UiRasterCache::Place(
    bool& startedOver
  )
  {
    startedOver = false;
    bool keepWhatFits = false;
    for (std::size_t i = 0; i < mQueued.size(); ++i) {
      Slot& slot = mQueued[i].slot;
      if (Allocate(slot.w, slot.h, slot)) {
        continue;
      }
      if (startedOver || keepWhatFits || mFrame < mRestUntil) {
        slot.w = 0; // drawn directly; resting, it waits for space rather than starting over
        continue;
      }
      if (mLastStartOver != 0u && mFrame - mLastStartOver < kThrashWithin) {
        if (!mGrow || mSide >= kLargeSize) {
          // full again so soon: the pieces don't fit together; what is in it stays, the rest is drawn directly,
          // and it doesn't start over for a while rather than being drawn anew every frame (new pieces still take
          // free space)
          keepWhatFits = true;
          mRestUntil = mFrame + kRestAfterThrash;
          slot.w = 0;
          continue;
        }
        mSide = kLargeSize; // the pieces in use don't fit the smaller texture: once, a larger one
      }
      // full: every piece is placed again from the start, the queued ones first
      startedOver = true;
      mLastStartOver = mFrame;
      mEpoch = NextEpoch();
      for (auto& [key, entry] : mEntries) {
        entry.placed = false;
        entry.ready = false;
      }
      mShelves.clear();
      mNextShelfY = 0;
      i = static_cast<std::size_t>(-1); // the loop's ++ brings it to 0
    }
    for (std::size_t i = 0; i < mQueued.size(); ++i) {
      const auto found = mEntries.find(mQueuedKeys[i]);
      if (found != mEntries.end() && mQueued[i].slot.w > 0) {
        found->second.slot = mQueued[i].slot;
        found->second.placed = true;
      }
    }
    return mQueued;
  }

  void UiRasterCache::Drawn()
  {
    for (const std::string& key : mQueuedKeys) {
      const auto found = mEntries.find(key);
      if (found != mEntries.end()) {
        found->second.queued = false;
        found->second.ready = found->second.placed;
      }
    }
    mQueuedKeys.clear();
    mQueued.clear();
    // a new frame; now and then the pieces not seen for a while are forgotten (their texels stay used until the
    // texture starts over)
    ++mFrame;
    if ((mFrame & 63u) == 0u) {
      for (auto it = mEntries.begin(); it != mEntries.end();) {
        if (mFrame - it->second.lastSeen > kForget) {
          TakeHandle(it->second);
          it = mEntries.erase(it);
          if (mForgetMovesEpoch) {
            mEpoch = NextEpoch();
          }
        } else {
          ++it;
        }
      }
    }
  }

  UiRasterCache::Usage UiRasterCache::Measure() const
  {
    Usage usage;
    usage.rows = mNextShelfY;
    for (const auto& [key, entry] : mEntries) {
      if (mFrame - entry.lastSeen <= kSeenWithin) {
        ++usage.live;
        usage.liveArea += static_cast<std::int64_t>(entry.slot.w) * entry.slot.h;
        usage.liveCells += static_cast<std::int64_t>(entry.slot.w + 1) * ShelfHeight(entry.slot.h + 1);
      }
    }
    return usage;
  }

  void UiRasterCache::GiveHandle(
    Entry& entry
  )
  {
    if (mFreeHandles.empty()) {
      entry.handle = static_cast<std::uint32_t>(mHandles.size());
      mHandles.emplace_back();
    } else {
      entry.handle = mFreeHandles.back();
      mFreeHandles.pop_back();
    }
    if (mNextSerial == 0u) {
      mNextSerial = 1u; // 0 says "no ticket"
    }
    mHandles[entry.handle] = Handle{&entry, mNextSerial++};
  }

  void UiRasterCache::TakeHandle(
    const Entry& entry
  )
  {
    mHandles[entry.handle] = Handle{};
    mFreeHandles.push_back(entry.handle);
  }

  void UiRasterCache::Clear()
  {
    mEpoch = NextEpoch();
    mEntries.clear();
    mHandles.clear();
    mFreeHandles.clear();
    mQueuedKeys.clear();
    mQueued.clear();
    mShelves.clear();
    mNextShelfY = 0;
    mLastStartOver = 0u;
    mRestUntil = 0u;
  }
} // namespace moho
