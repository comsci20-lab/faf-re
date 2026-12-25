// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/console/CConCommand.h"

namespace moho
{
  /**
   * A console command bound to one handler function. Each instance is a
   * namespace-scope global: its constructor registers it and its destructor
   * (run through `atexit`) unregisters it.
   */
  class CConFunc final : public CConCommand
  {
  public:
    using Callback = void(__cdecl*)(const fa::vector<fa::string>& args);

    /**
     * const char* name, const char* description, Callback callback
     *
     * Runs base command initialization/registration and stores the handler.
     */
    CConFunc(const char* name, const char* description, Callback callback) noexcept;

    /**
     * Forwards command args to the stored handler.
     */
    void Handle(const fa::vector<fa::string>& args) override;

    Callback mFunc;
  };
} // namespace moho
