// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "BadRefCast.h"

#include <string>

using namespace scfa;

namespace
{
  [[nodiscard]] std::string BuildBadRefCastMessage(
    const char* const prefix,
    const char* const fromType,
    const char* const toType
  )
  {
    const char* const resolvedPrefix = prefix ? prefix : "type fault: can't convert ";

    std::string message(resolvedPrefix);
    message += fromType ? fromType : "";
    message += " to ";
    message += toType ? toType : "";
    return message;
  }
} // namespace

/**
 * Builds the bad-reference-cast exception payload from a C-string message.
 */
BadRefCast::BadRefCast(
  const char* const message
)
  : std::runtime_error(message)
{}

/**
 * Builds one formatted cast failure payload:
 * `prefix_or_default + fromType + " to " + toType`.
 */
BadRefCast::BadRefCast(
  const char* const prefix,
  const char* const fromType,
  const char* const toType
)
  : std::runtime_error(BuildBadRefCastMessage(prefix, fromType, toType))
{}

BadRefCast::BadRefCast(
  const std::runtime_error& error
)
  : std::runtime_error(error)
{}

/**
 * Destroys the bad-reference-cast runtime_error payload.
 */
BadRefCast::~BadRefCast() noexcept = default;
