// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "SerializationError.h"

using namespace scfa;

/**
 * Builds the serialization exception payload from a C-string message.
 */
SerializationError::SerializationError(
  const char* const message
)
  : std::runtime_error(message)
{}

/**
 * Destroys runtime_error-backed serialization exception state.
 */
SerializationError::~SerializationError() noexcept = default;
