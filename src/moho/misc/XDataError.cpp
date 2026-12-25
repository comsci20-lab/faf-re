// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "XDataError.h"

namespace
{
} // namespace

using namespace moho;

/**
 * Constructs one data-error object from a message payload.
 */
XDataError::XDataError(
  const char* const message
)
  : XException(message)
{}

/**
 * Copy-constructs data-error payload and inherited exception lanes.
 */
XDataError::XDataError(
  const XDataError& other
)
  : XException(other)
{}

/**
 * Destroys data-error payload and inherited exception state.
 */
XDataError::~XDataError() noexcept = default;
