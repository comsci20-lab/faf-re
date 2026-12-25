// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: see UiQuietFrames.h.

#include "moho/ui/UiQuietFrames.h"

namespace moho
{
  void UiQuietFrames::Ask(
    const int most
  ) noexcept
  {
    mMost = most;
    mCalled = false;
  }

  bool UiQuietFrames::Skip(
    const std::uint64_t changes,
    float& seconds
  ) noexcept
  {
    if (mCalled && mSeen == changes && mSkipped < mMost) {
      ++mSkipped;
      mSeconds += seconds;
      return true;
    }
    // counted before the call: what the call itself changes is looked at once more
    mSeen = changes;
    mCalled = true;
    mSkipped = 0;
    seconds += mSeconds;
    mSeconds = 0.0f;
    return false;
  }
} // namespace moho
