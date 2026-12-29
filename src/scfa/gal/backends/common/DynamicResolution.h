// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>

// Added in our engine implementation: a render resolution that follows the frame rate. The world is already drawn at
// a share of the view and rebuilt to full size by the temporal resolve (RenderScale.h, `ren_RenderScale`); here that
// share is chosen frame by frame so the card keeps a frame rate the player asked for. The share goes down only when
// the frame is late and the frame thread spent part of it waiting for the card, so a frame the processor made late
// never costs sharpness, and it goes back up as soon as the card has time to spare. A smaller share that does not
// shorten the frame (a display's refresh paces it) is taken back.
namespace scfa::gal
{
  /**
   * What the last presented frame took: written by the device when it presents, read by whoever paces the picture.
   * `gpuWaitMs` is how long the frame thread stood waiting for the card to free a frame slot (a wait for the display
   * in the present is not counted); below 0 the device does not measure it.
   */
  struct FramePacing
  {
    float frameMs = 0.0f;
    float gpuWaitMs = -1.0f;
    std::uint32_t frame = 0U;
  };
  inline FramePacing gFramePacing;

  /**
   * The device presented a frame and has its next frame slot: `waitStart` is when it began to wait for that slot.
   * Frame thread only.
   */
  inline void NoteFramePresented(
    const std::chrono::steady_clock::time_point waitStart
  ) noexcept
  {
    static std::chrono::steady_clock::time_point sLast{};
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    const auto milliseconds = [](const std::chrono::steady_clock::duration span) {
      return std::chrono::duration<float, std::milli>(span).count();
    };
    gFramePacing.gpuWaitMs = milliseconds(now - waitStart);
    gFramePacing.frameMs = sLast == std::chrono::steady_clock::time_point{} ? 0.0f : milliseconds(now - sLast);
    sLast = now;
    ++gFramePacing.frame;
  }

  /**
   * The frame rate to hold: the player's own from 0 up (0: none). Below 0 it is `limitFps`, the frame rate limit,
   * while the render resolution is `automatic`, and none beside a resolution the player picked.
   */
  [[nodiscard]] inline float DynamicResolutionTargetFps(
    const float own,
    const bool automatic,
    const float limitFps
  ) noexcept
  {
    return own >= 0.0f ? own : (automatic ? limitFps : 0.0f);
  }

  /**
   * The share of a display for the share that was chosen under another display's ceiling: both go equally far below
   * what they may have. `floor` is the smallest share, and a ceiling below it stands.
   */
  [[nodiscard]] inline float DynamicResolutionShareFor(
    const float share,
    const float itsCeiling,
    const float ceiling,
    const float floor
  ) noexcept
  {
    const float part = itsCeiling > 0.0f ? std::min(share / itsCeiling, 1.0f) : 1.0f;
    return share == itsCeiling ? ceiling : std::clamp(part * ceiling, std::min(floor, ceiling), ceiling);
  }

  class DynamicResolution
  {
  public:
    struct Settings
    {
      float targetFps = 0.0f; ///< the frame rate to hold; 0 or less: the ceiling, always
      float floor = 0.5f;     ///< the smallest share
      float ceiling = 1.0f;   ///< the largest share: what the player set
    };

    static constexpr std::uint32_t kHoldFrames = 8U;      ///< frames a new share is kept before it is judged
    static constexpr std::uint32_t kFirstProbe = 120U;    ///< frames at rest before a larger share is tried
    static constexpr std::uint32_t kIdleRaise = 30U;      ///< the same while the card is not the limit
    static constexpr std::uint32_t kLongestBackoff = 16U; ///< a try that did not fit doubles the rest, up to this
    static constexpr float kLate = 1.02f;                 ///< a frame this many targets long is late
    static constexpr std::uint32_t kLateFrames = 3U;      ///< late frames in a row before the share goes down
    static constexpr float kSpare = 0.88f;                ///< under this many targets the card has time to spare
    /// A smaller share must shorten the frame by this much of the pixels it cut, or it is taken back; a larger one
    /// tried after that may lengthen it by no more than this much of the pixels it added.
    static constexpr float kGainShare = 0.25f;
    /// Frames whose typical one stands for the pace before a change, and the last of the hold that stand for it after.
    static constexpr std::uint32_t kRecentFrames = 8U;
    static constexpr std::uint32_t kJudgedFrames = 5U;

    /**
     * One presented frame of `frameMs`, `gpuWaitMs` of it spent waiting for the card (below 0: not measured, the
     * ceiling is returned). Returns the share of the view's width and height the next frame draws the world at.
     */
    [[nodiscard]] float Frame(
      const Settings& settings,
      const float frameMs,
      const float gpuWaitMs
    ) noexcept
    {
      // The ceiling is the player's own setting: a floor above it gives way.
      const float ceiling = std::clamp(settings.ceiling, 0.1f, 1.0f);
      const float floor = std::clamp(settings.floor, 0.1f, ceiling);
      if (!(settings.targetFps > 0.0f) || gpuWaitMs < 0.0f || !(frameMs > 0.0f)) {
        Reset();
        return ceiling;
      }
      if (!mRunning) {
        mRunning = true;
        mShare = ceiling;
        mFrameMs = 0.0f;
      }
      mShare = std::clamp(mShare, floor, ceiling);

      // A stall (a load, another program) counts as three targets at most, so one long frame moves the share little.
      const float target = 1000.0f / settings.targetFps;
      const float sample = std::min(frameMs, 3.0f * target);
      const float wait = std::min(gpuWaitMs, sample);
      if (mFrameMs <= 0.0f) {
        mFrameMs = sample;
        mWaitMs = wait;
      } else {
        mFrameMs += 0.25f * (sample - mFrameMs);
        mWaitMs += 0.25f * (wait - mWaitMs);
      }
      // The gain of a change is read from whole frame times, which may be many targets long.
      mRecent[mRecentAt++ % kRecentFrames] = frameMs;
      ++mSinceChange;
      mLateRun = sample > target * kLate ? mLateRun + 1U : 0U;
      mNoGainRest -= mNoGainRest > 0U ? 1U : 0U;
      if (mHold > 0U) {
        --mHold;
        return mShare;
      }
      if (mJudge == Judge::Smaller) {
        // A smaller share that did not shorten the frame: the card's pixel work is not what paces it (a display's
        // refresh can hold the card's fence back just as a slow card does). Taken back, and not tried for a while.
        mJudge = Judge::None;
        const float cut = 1.0f - (mShare * mShare) / (mAnchorShare * mAnchorShare);
        if (TypicalRecent(kJudgedFrames) > mAnchorMs * (1.0f - kGainShare * cut)) {
          mNoGainRest = kFirstProbe * mNoGainBackoff;
          mNoGainBackoff = std::min(mNoGainBackoff * 2U, kLongestBackoff);
          mLargerCosts = false;
          Set(std::clamp(mAnchorShare, floor, ceiling), false);
          return mShare;
        }
        mNoGainBackoff = 1U;
      } else if (mJudge == Judge::Larger) {
        // A larger share tried while smaller ones gain nothing: kept unless the frame grew with it.
        mJudge = Judge::None;
        const float added = (mShare * mShare) / (mAnchorShare * mAnchorShare) - 1.0f;
        if (TypicalRecent(kJudgedFrames) > mAnchorMs * (1.0f + kGainShare * added)) {
          mLargerCosts = true;
          Set(std::clamp(mAnchorShare, floor, ceiling), false);
          return mShare;
        }
      }

      // Late for kLateFrames frames in a row: one long frame is a hitch, not the card's pace.
      const bool late = mFrameMs > target * kLate && mLateRun >= kLateFrames;
      const bool cardIsLimit = mWaitMs > std::max(0.5f, 0.12f * mFrameMs);
      if (late && cardIsLimit && mNoGainRest == 0U) {
        if (mShare > floor) {
          // The card's work follows the pixel count, the square of the share; aim a little under the target.
          const float factor = std::clamp(std::sqrt(0.96f * target / mFrameMs), 0.8f, 0.98f);
          if (mProbed && mSinceChange < 4U * kHoldFrames) {
            mBackoff = std::min(mBackoff * 2U, kLongestBackoff); // the larger share did not fit: try later
          }
          mJudge = Judge::Smaller;
          mAnchorShare = mShare;
          mAnchorMs = TypicalRecent(kRecentFrames);
          Set(std::max(floor, mShare * factor), false);
        }
        return mShare;
      }
      if (mShare >= ceiling) {
        return mShare;
      }
      if (mProbed && mSinceChange >= 4U * kHoldFrames) {
        mProbed = false; // the larger share held
        mBackoff = 1U;
      }
      if (mFrameMs < target * kSpare) {
        const float factor = std::clamp(std::sqrt(target * 0.94f / mFrameMs), 1.01f, 1.05f);
        mBackoff = 1U;
        mJudge = Judge::None;
        Set(std::min(ceiling, mShare * factor), false);
      } else if (late && cardIsLimit) {
        // Late, and smaller gained nothing: sharpness that costs no time is given back, a tenth at a time.
        if (!mLargerCosts) {
          mJudge = Judge::Larger;
          mAnchorShare = mShare;
          mAnchorMs = TypicalRecent(kRecentFrames);
          Set(std::min(ceiling, mShare * 1.1f), false);
        }
      } else if (mSinceChange >= (cardIsLimit && mNoGainRest == 0U ? kFirstProbe : kIdleRaise) * mBackoff) {
        // Inside the band the frame time says nothing about spare time (a frame limit pins it): try a little more.
        mJudge = Judge::None;
        Set(std::min(ceiling, mShare * 1.03f), true);
      }
      return mShare;
    }

    /** The share the last Frame returned. */
    [[nodiscard]] float Share() const noexcept
    {
      return mShare;
    }

    /** The smoothed frame time the last decision used, ms. */
    [[nodiscard]] float SmoothedFrameMs() const noexcept
    {
      return mFrameMs;
    }

    /** Forgets what was measured: the next Frame starts at the ceiling. */
    void Reset() noexcept
    {
      mRunning = false;
      mShare = 1.0f;
      mFrameMs = 0.0f;
      mWaitMs = 0.0f;
      mRecentAt = 0U;
      mHold = 0U;
      mSinceChange = 0U;
      mLateRun = 0U;
      mBackoff = 1U;
      mProbed = false;
      mJudge = Judge::None;
      mNoGainRest = 0U;
      mNoGainBackoff = 1U;
      mLargerCosts = false;
    }

  private:
    enum class Judge : std::uint8_t
    {
      None,
      Smaller, // a smaller share whose gain is still to be seen
      Larger,  // a larger share tried while smaller ones gain nothing
    };

    // The middle one of the last `count` frame times: a stall, and the short frames that catch up after it, stay
    // out of it.
    [[nodiscard]] float TypicalRecent(
      const std::uint32_t count
    ) const noexcept
    {
      const std::uint32_t have = std::min(std::min(count, mRecentAt), kRecentFrames);
      if (have == 0U) {
        return mFrameMs;
      }
      float sorted[kRecentFrames];
      for (std::uint32_t back = 1U; back <= have; ++back) {
        sorted[back - 1U] = mRecent[(mRecentAt - back) % kRecentFrames];
      }
      std::sort(sorted, sorted + have);
      return sorted[have / 2U];
    }

    void Set(
      const float share,
      const bool probe
    ) noexcept
    {
      mShare = share;
      mHold = kHoldFrames;
      mSinceChange = 0U;
      mProbed = probe;
    }

    bool mRunning = false;
    float mShare = 1.0f;
    float mFrameMs = 0.0f; // smoothed
    float mWaitMs = 0.0f;  // smoothed
    std::uint32_t mHold = 0U;
    std::uint32_t mSinceChange = 0U;
    std::uint32_t mLateRun = 0U;
    std::uint32_t mBackoff = 1U;
    bool mProbed = false;           // the last change was a try at a larger share
    Judge mJudge = Judge::None;     // the change whose effect on the frame time is still to be seen
    float mRecent[kRecentFrames]{}; // the last whole frame times, a ring
    std::uint32_t mRecentAt = 0U;
    float mAnchorShare = 1.0f; // the share and the typical frame time the judged change started from
    float mAnchorMs = 0.0f;
    std::uint32_t mNoGainRest = 0U; // frames in which the share is not lowered
    std::uint32_t mNoGainBackoff = 1U;
    bool mLargerCosts = false; // in that rest: a larger share made the frame longer
  };
} // namespace scfa::gal
