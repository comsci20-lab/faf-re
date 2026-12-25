// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <stdexcept>

namespace scfa
{
  class BadRefCast : public std::runtime_error
  {
  public:
    /**
     * Builds the bad-reference-cast exception payload from a C-string message.
     */
    explicit BadRefCast(const char* message);

    /**
     * Builds one formatted cast failure payload:
     * `prefix_or_default + fromType + " to " + toType`.
     */
    BadRefCast(const char* prefix, const char* fromType, const char* toType);

    explicit BadRefCast(const std::runtime_error& error);

    /**
     * Destroys the bad-reference-cast runtime_error payload.
     */
    ~BadRefCast() noexcept override;
  };
} // namespace scfa
