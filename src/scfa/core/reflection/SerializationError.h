// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <stdexcept>

namespace scfa
{
  class SerializationError : public std::runtime_error
  {
  public:
    /**
     * Builds the serialization exception payload from a C-string message.
     */
    explicit SerializationError(const char* message);

    explicit SerializationError(
      const std::runtime_error& error
    )
      : std::runtime_error(error.what())
    {}

    /**
     * Destroys runtime_error-backed serialization exception state.
     */
    ~SerializationError() noexcept override;
  };
} // namespace scfa
