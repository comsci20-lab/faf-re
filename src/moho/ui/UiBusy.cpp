// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: when the busy spinner shows (UiBusy.h); its drawing is in UiBusyDraw.cpp.

#include "moho/ui/UiBusy.h"

#include <algorithm>
#include <cmath>

namespace moho
{
  double UiBusyState::SlowSeconds(
    const double nowSeconds
  ) const
  {
    const double windowStart = nowSeconds - kUiBusyWindow;
    double slow = 0.0;
    for (int i = 0; i < kSlowKept; ++i) {
      const double end = mSlowEnd[i];
      if (mSlowGap[i] > 0.0 && end > windowStart) {
        slow += end - std::max(end - mSlowGap[i], windowStart); // the part of the frame inside the window
      }
    }
    return slow;
  }

  float UiBusyState::OnFrame(
    const double nowSeconds
  )
  {
    if (!mStarted) {
      mStarted = true;
      mLastFrame = nowSeconds;
      return 0.0f;
    }
    const double gap = nowSeconds - mLastFrame;
    mLastFrame = nowSeconds;
    if (gap >= kUiBusySlowFrame) {
      mSlowEnd[mSlowNext] = nowSeconds;
      mSlowGap[mSlowNext] = gap;
      mSlowNext = (mSlowNext + 1) % kSlowKept;
    }
    const double slow = SlowSeconds(nowSeconds);
    if (slow >= kUiBusyShowSlow || (mShowing && slow >= kUiBusyKeepSlow)) {
      mShowing = true;
      mShownUntil = nowSeconds + kUiBusyHold;
    }
    if (!mShowing) {
      return 0.0f;
    }
    if (nowSeconds <= mShownUntil) {
      return 1.0f;
    }
    const double faded = (nowSeconds - mShownUntil) / kUiBusyFade;
    if (faded >= 1.0) {
      mShowing = false;
      return 0.0f;
    }
    return static_cast<float>(1.0 - faded);
  }

  float UiBusyDotAlpha(
    const int index,
    const double nowSeconds
  )
  {
    const double turns = nowSeconds * kUiBusyTurnsPerSecond;
    const int lead = static_cast<int>(std::floor((turns - std::floor(turns)) * kUiBusyDots)) % kUiBusyDots;
    const int behind = ((lead - index) % kUiBusyDots + kUiBusyDots) % kUiBusyDots;
    return 1.0f - 0.85f * static_cast<float>(behind) / static_cast<float>(kUiBusyDots - 1);
  }
} // namespace moho
