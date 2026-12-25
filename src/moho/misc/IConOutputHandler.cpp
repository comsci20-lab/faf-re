// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/misc/IConOutputHandler.h"

namespace
{
  /**
   * Process-wide intrusive list head for console output handlers.
   */
  moho::ConOutputHandlerList gConsoleOutputHandlers;
} // namespace

/**
 * Sets up the base console-output handler as a singleton-style intrusive list node.
 */
moho::IConOutputHandler::IConOutputHandler() noexcept = default;

/**
 * Returns the process-wide intrusive list head for console output handlers.
 */
moho::ConOutputHandlerList& moho::CON_GetOutputHandlers()
{
  return gConsoleOutputHandlers;
}
