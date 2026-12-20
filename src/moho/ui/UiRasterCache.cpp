// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
// Added in our engine implementation: see UiRasterCache.h.

#include "moho/ui/UiRasterCache.h"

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

  bool UiRasterCache::Find(
    const std::string_view key,
    const int w,
    const int h,
    Slot& slot,
    bool& queue
  )
  {
    queue = false;
    if (w <= 0 || h <= 0 || w > kMaxSide || h > kMaxSide || w * h > kMaxArea) {
      return false;
    }
    mScratch.assign(key);
    auto found = mEntries.find(mScratch);
    if (found == mEntries.end()) {
      Entry entry;
      entry.lastSeen = mFrame;
      entry.slot.w = w;
      entry.slot.h = h;
      mEntries.emplace(mScratch, entry);
      return false;
    }
    Entry& entry = found->second;
    if (entry.lastSeen != mFrame) {
      entry.seenBefore = entry.lastSeen;
      entry.lastSeen = mFrame;
    }
    if (entry.ready) {
      slot = entry.slot;
      return true;
    }
    queue = !entry.queued && entry.seenBefore != 0u && mFrame - entry.seenBefore <= kSeenWithin && mFrame >= mRestUntil;
    return false;
  }

  void UiRasterCache::QueueDraw(
    const std::string_view key,
    const std::uint32_t payload
  )
  {
    mScratch.assign(key);
    const auto found = mEntries.find(mScratch);
    if (found == mEntries.end() || found->second.queued) {
      return;
    }
    found->second.queued = true;
    mQueuedKeys.push_back(mScratch);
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
      if (shelf.h == cellH && shelf.x + cellW <= kSize) {
        slot.x = shelf.x;
        slot.y = shelf.y;
        shelf.x += cellW;
        return true;
      }
    }
    const int top = mShelves.empty() ? 1 : mNextShelfY;
    if (top + cellH > kSize || 1 + cellW > kSize) {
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
      if (startedOver || keepWhatFits) {
        slot.w = 0; // drawn directly
        continue;
      }
      if (mLastStartOver != 0u && mFrame - mLastStartOver < kThrashWithin) {
        // full again so soon: the pieces don't fit together; what is in it stays, the rest is drawn directly, and
        // nothing new is queued for a while rather than the texture being drawn anew every frame
        keepWhatFits = true;
        mRestUntil = mFrame + kRestAfterThrash;
        slot.w = 0;
        continue;
      }
      // full: every piece is placed again from the start, the queued ones first
      startedOver = true;
      mLastStartOver = mFrame;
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
          it = mEntries.erase(it);
        } else {
          ++it;
        }
      }
    }
  }

  void UiRasterCache::Clear()
  {
    mEntries.clear();
    mQueuedKeys.clear();
    mQueued.clear();
    mShelves.clear();
    mNextShelfY = 0;
    mLastStartOver = 0u;
    mRestUntil = 0u;
  }
} // namespace moho
