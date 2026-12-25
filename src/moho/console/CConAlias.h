// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "legacy/containers/String.h"
#include "moho/console/CConCommand.h"

namespace moho
{
  /**
   * A console command that expands to another command line. Each instance is
   * a namespace-scope global: its constructor registers it and its destructor
   * (run through `atexit`) frees the text and unregisters it. Every
   * `TSimConVar`/`CSimConFunc` has one, `"<name>"` -> `"DoSimCommand <name>"`,
   * so the user console forwards to the sim.
   */
  class CConAlias final : public CConCommand
  {
  public:
    /**
     * const char* name, const char* description, const char* aliasText Runs base command initialization/registration,
     * then copies the expansion text.
     */
    CConAlias(const char* name, const char* description, const char* aliasText);

    /**
     * Executes the alias text and appends escaped runtime command arguments.
     */
    void Handle(const fa::vector<fa::string>& args) override;

    fa::string mAliasText;
  };
} // namespace moho
