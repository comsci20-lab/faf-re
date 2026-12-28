// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <deque>
#include <optional>

#include "remote/client/GameTick.h"
#include "remote/client/InterpBuffer.h"

// Added in our engine implementation, server mode: the game client's frame loop over the view buffer, for the tools
// that play it with no game (DisplayModel.h, tools/predict-replay). The queue and `HasSyncData`'s rule are the network
// driver's (NetworkSimDriver.cpp), the tick fraction is `CWldSession::SessionFrame`'s: a beat the game stood in (a
// pause) gets no display time, and while it stands nothing is made up.

namespace scfa::remote::client
{
  class CDisplayClock
  {
  public:
    struct SItem
    {
      SBeatStamp stamp;           // the buffer's, in beats
      CGameTick::SStamp game;     // what the session sees
      double serverSeconds = 0.0; // a view's server stamp; 0 for a made-up beat
      bool ticked = true;         // the sim ticked in the view's beat
    };

    explicit CDisplayClock(
      CInterpBuffer& buffer
    ) noexcept
      : mBuffer(buffer)
    {}

    void OnView(
      const std::int32_t beat,
      const double serverSeconds,
      const double now,
      const bool ticked
    )
    {
      mGameTick.OnView(beat, ticked, -1);
      Queue(mBuffer.OnView(beat, serverSeconds, now), serverSeconds, ticked);
    }

    /** The first beat, as soon as there is one; with `hold`, once the buffer has its depth. Whether it was taken. */
    template <typename TTaken>
    [[nodiscard]] bool Start(
      const double now,
      const bool hold,
      TTaken&& taken
    )
    {
      if (mQueue.empty() || (hold && mBuffer.HoldStart())) {
        return false;
      }
      Take(now, taken);
      mSinceTick = 0.0;
      return true;
    }

    /**
     * One frame of `beats` at the display's rate, `taken(item)` for each beat taken. Whether the session waited for a
     * beat that didn't come.
     */
    template <typename TTaken>
    [[nodiscard]] bool Frame(
      const double now,
      const double beats,
      TTaken&& taken
    )
    {
      if (!mLastWasTick) {
        mSinceTick = 1.0;
      } else {
        mSinceTick += beats;
      }
      const std::int32_t tickAtFrameStart = mTick;
      const std::int32_t targetTick = mTick + static_cast<std::int32_t>(std::floor(mSinceTick));
      bool waited = false;
      for (int applied = 0; applied < 100 && mTick < targetTick; ++applied) {
        if (mQueue.empty()) {
          if (mStanding) {
            break;
          }
          const std::optional<SBeatStamp> made = mBuffer.OnUnderrun(now);
          if (!made) {
            waited = true;
            break;
          }
          Queue(*made, 0.0, true);
        } else if (mStanding && mBuffer.HoldStanding(mQueue.front().stamp.tick, now)) {
          break;
        }
        Take(now, taken);
      }
      mSinceTick = std::clamp(mSinceTick - static_cast<double>(mTick - tickAtFrameStart), 0.0, 1.0);
      return waited;
    }

    /** The game stands on the screen. */
    [[nodiscard]] bool Standing() const noexcept
    {
      return mStanding;
    }

  private:
    void Queue(
      const SBeatStamp& stamp,
      const double serverSeconds,
      const bool ticked
    )
    {
      mQueue.push_back(SItem{stamp, mGameTick.Stamp(stamp.tick, stamp.advanced), serverSeconds, ticked});
    }

    template <typename TTaken>
    void Take(
      const double now,
      TTaken& taken
    )
    {
      const SItem item = mQueue.front();
      mQueue.pop_front();
      mTick = item.game.tick;
      mLastWasTick = item.game.advanced;
      taken(item);
      mBuffer.OnTaken(item.stamp, now);
      // A catch-up beat of a paused view stands too.
      mStanding = !item.game.advanced && (item.stamp.advanced || !item.ticked);
    }

    CInterpBuffer& mBuffer;
    CGameTick mGameTick;
    std::deque<SItem> mQueue;
    std::int32_t mTick = 0; // the session's
    bool mLastWasTick = true;
    bool mStanding = false;
    double mSinceTick = 0.0; // beats of display time since the last tick
  };
} // namespace scfa::remote::client
