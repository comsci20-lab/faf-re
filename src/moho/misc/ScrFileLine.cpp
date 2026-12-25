// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/misc/ScrFileLine.h"

#include <cstddef>
#include <cstring>
#include <exception>
#include <new>
#include <string>

namespace
{
  void ExpandTabsToVisualColumns(
    fa::string& text
  )
  {
    std::size_t tabIndex = text.find("\t", 0U, 1U);
    while (tabIndex != fa::string::npos) {
      const std::size_t replacementWidth = 4U - (tabIndex & 0x3U);
      const std::string spaces(replacementWidth, ' ');
      if (!text.replace(tabIndex, 1U, spaces)) {
        break;
      }
      tabIndex = text.find("\t", 0U, 1U);
    }
  }
} // namespace

/**
 * Initializes one script-source line row with line-number text and tab-expanded
 * source content.
 */
moho::ScrFileLine::ScrFileLine(
  const int lineNumberOneBased,
  const fa::string& sourceLineText
)
  : mMarkerState(-1)
  , mLineNumberText()
  , mSourceText()
{
  const std::string lineNumberText = std::to_string(lineNumberOneBased);
  mLineNumberText.assign(lineNumberText.c_str(), lineNumberText.size());
  mSourceText.assign(sourceLineText, 0U, fa::string::npos);
  ExpandTabsToVisualColumns(mSourceText);
}

/**
 * Duplicates marker state and both embedded string lanes of the source row, initializing each string member to empty
 * SSO state and then assigning the owning-copy of the corresponding source string.
 */
moho::ScrFileLine::ScrFileLine(
  const ScrFileLine& other
)
  : mMarkerState(other.mMarkerState)
  , mLineNumberText()
  , mSourceText()
{
  mLineNumberText.assign_owned(other.mLineNumberText.view());
  mSourceText.assign_owned(other.mSourceText.view());
}

/**
 * Releases both line-text storage lanes.
 */
moho::ScrFileLine::~ScrFileLine()
{
  mSourceText.tidy(true, 0U);
  mLineNumberText.tidy(true, 0U);
}
