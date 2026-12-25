// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "SSyncFilter.h"

#include <cstddef>

void moho::CopySyncFilterMaskPayload(
  SSyncFilterMaskBlock& target,
  const SSyncFilterMaskBlock& source
)
{
  target.mFirstWordIndex = source.mFirstWordIndex;
  target.mWords.ResetFrom(source.mWords);
}

/**
 * Releases heap-backed lanes for both mask vectors and restores their inline
 * storage metadata before `geoCams` is destructed by member teardown order.
 */
moho::SSyncFilter::~SSyncFilter()
{
  maskB.mWords.ResetStorageToInline();
  maskA.mWords.ResetStorageToInline();
}

void moho::SSyncFilter::CopyFrom(
  const SSyncFilter& source
)
{
  focusArmy = source.focusArmy;
  geoCams = source.geoCams;
  CopySyncFilterMaskPayload(maskA, source.maskA);
  optionFlag = source.optionFlag;
  CopySyncFilterMaskPayload(maskB, source.maskB);
}
