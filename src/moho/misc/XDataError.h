// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "XException.h"

namespace moho
{
  class XDataError : public XException
  {
  public:
    using XException::XException;

    /**
     * Constructs one data-error object from a message payload by initializing
     * base `XException` state and rebinding the dynamic type to `XDataError`.
     */
    explicit XDataError(const char* message);

    /**
     * Copy-constructs data-error payload and inherited exception lanes.
     */
    XDataError(const XDataError& other);

    /**
     * Destroys data-error payload and inherited exception state.
     */
    ~XDataError() noexcept override;
  };
} // namespace moho
