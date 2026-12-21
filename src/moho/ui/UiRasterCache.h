// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
// Added in our engine implementation: the bookkeeping of the interface's raster cache. A vector piece (a shape
// layer or a picture) that looks the same two frames running is drawn once by the GPU into one texture, at its
// exact pixel size and offset, and read from there after; one that changes every frame (an animation) is drawn
// directly each time. No GPU code here: MsdfTextGpuRenderer owns the texture and draws into it.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace moho
{
  class UiRasterCache
  {
  public:
    static constexpr int kSize = 2048;            // the texture's side, in texels
    static constexpr int kMaxSide = 1024;         // a piece wider or taller is always drawn directly
    static constexpr int kMaxArea = 512 * 512;    // and so is one this many pixels
    static constexpr std::uint32_t kForget = 600; // frames a piece may go unseen before its place is forgotten

    struct Slot
    {
      int x = 0; // the texel of the piece's top-left pixel
      int y = 0;
      int w = 0;
      int h = 0;
    };

    /** A piece waiting to be drawn into the texture: its slot, and what the caller keeps to draw it. */
    struct Queued
    {
      Slot slot;
      std::uint32_t payload = 0u;
    };

    /** A piece Find returned as in the texture, held by its caller; Touch tells whether it still is. */
    struct Ticket
    {
      const void* entry = nullptr;
      std::uint32_t epoch = 0u;
    };

    /**
     * The piece with these key bytes, `w` x `h` pixels: true with its slot when it is in the texture. Otherwise it
     * is drawn directly this frame, and `queue` says whether to hand it over now (QueueDraw) to be drawn into the
     * texture before the next frame: it was seen in an earlier frame too. With `ticket`, a found piece's ticket.
     */
    [[nodiscard]] bool Find(std::string_view key, int w, int h, Slot& slot, bool& queue, Ticket* ticket = nullptr);

    /** A ticket's piece seen this frame, as Find would: true while it is still in the texture at the same slot. */
    [[nodiscard]] bool Touch(const Ticket& ticket);

    /** After Find said `queue`: what the caller keeps (an index into its own list) to draw the piece later. */
    void QueueDraw(std::string_view key, std::uint32_t payload);

    /**
     * The pieces to draw into the texture now, each given its place; a full texture starts over (`started over`
     * set, and every piece it held is drawn directly until it is placed again). Then a new frame begins.
     */
    [[nodiscard]] const std::vector<Queued>& Place(bool& startedOver);

    /** After the queued pieces were drawn into the texture: they are read from it from now on. */
    void Drawn();

    /** Forgets everything (a new device, the cache turned off). */
    void Clear();

    [[nodiscard]] std::size_t Size() const
    {
      return mEntries.size();
    }

  private:
    struct Entry
    {
      Slot slot;
      std::uint32_t lastSeen = 0u;
      std::uint32_t seenBefore = 0u; // the frame it was seen in before `lastSeen`, 0 for none
      bool placed = false;           // it has a slot (drawn or about to be)
      bool ready = false;            // drawn into the texture
      bool queued = false;
    };

    [[nodiscard]] bool Allocate(int w, int h, Slot& slot);

    // Keys run to a few hundred bytes (a shape's whole record): hashed eight bytes at a time, and looked up as the
    // caller's bytes without copying them into a string first.
    struct KeyHash
    {
      using is_transparent = void;
      [[nodiscard]] std::size_t operator()(std::string_view key) const noexcept;
    };
    struct KeyEqual
    {
      using is_transparent = void;
      [[nodiscard]] bool operator()(
        const std::string_view a,
        const std::string_view b
      ) const noexcept
      {
        return a == b;
      }
    };

    std::unordered_map<std::string, Entry, KeyHash, KeyEqual> mEntries;
    std::vector<std::string> mQueuedKeys;
    std::vector<Queued> mQueued;
    std::uint32_t mFrame = 1u;
    // changes whenever a held entry may be gone or moved (forgotten, start over, cleared); process-wide, so a cache
    // made anew (a new device) never repeats an older one's
    std::uint32_t mEpoch = NextEpoch();
    [[nodiscard]] static std::uint32_t NextEpoch();
    // shelves: rows of pieces of about one height, filled left to right
    struct Shelf
    {
      int y = 0;
      int h = 0;
      int x = 0;
    };
    std::vector<Shelf> mShelves;
    int mNextShelfY = 0;
    std::uint32_t mLastStartOver = 0u; // the frame the texture last started over
    std::uint32_t mRestUntil = 0u;     // no new pieces are queued before this frame
  };
} // namespace moho
