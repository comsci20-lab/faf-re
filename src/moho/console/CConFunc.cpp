// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/console/CConFunc.h"

/**
 * const char* name, const char* description, Callback callback
 *
 * Initializes base command metadata/registration, then stores the handler.
 */
moho::CConFunc::CConFunc(
  const char* const name,
  const char* const description,
  const Callback callback
) noexcept
  : CConCommand(name, description)
  , mFunc(callback)
{}

/**
 * Invokes the stored handler with the command args.
 */
void moho::CConFunc::Handle(
  const fa::vector<fa::string>& args
)
{
  mFunc(args);
}
