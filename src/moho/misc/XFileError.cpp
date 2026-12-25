// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "XFileError.h"

#include <algorithm>
#include <cstring>

using namespace moho;

/**
 * Builds file-error exception payload and adopts provided callstack snapshot.
 */
XFileError::XFileError(
  const std::string& message,
  const std::uintptr_t* const callstack,
  const std::uint32_t frameCount
)
  : XException(message.c_str(), false)
{
  mTopStack = frameCount;

  if (mTopStack != 0) {
    const std::uint32_t copyCount = std::min<std::uint32_t>(mTopStack, static_cast<std::uint32_t>(mCallstack.size()));
    // Copy native return-address slots.
    std::copy_n(callstack, copyCount, mCallstack.data());
  }
}

/**
 * Copy-constructs file-error payload and inherited exception lanes.
 */
XFileError::XFileError(
  const XFileError& other
)
  : XException(other)
{}

/**
 * Destroys file-error payload and base exception state.
 */
XFileError::~XFileError() noexcept = default;
