// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/containers/String.h"

namespace moho
{
  class IWinApp
  {
  public:
    /**
     * Initializes app identity strings used by startup/logging flows.
     */
    IWinApp(scfa::StrArg shortNameArg, scfa::StrArg longNameArg);

    /**
     * Releases owned string buffers and resets base app identity state.
     */
    virtual ~IWinApp();

    /**
     * std::basic_string<char,...>&, bool
     *
     * Default command-line help text provider.
     */
    virtual bool AppGetHelpText(fa::string& outHelpText, bool shortMode);

    /**
     * Performs shared app service bootstrap before concrete app init.
     */
    virtual bool AppInitCommonServices();

    /**
     * Concrete app startup phase.
     */
    virtual bool Init() = 0;

    /**
     * Concrete app main-frame phase.
     */
    virtual void Main() = 0;

    /**
     * Concrete app shutdown phase.
     */
    virtual void Destroy() = 0;

    /**
     * Low-level keyboard-hook gating probe (default false).
     */
    virtual bool AppDoSuppressWindowsKeys() const;

    /**
     * Returns the cached process exit code lane stored in `exitValue`.
     */
    [[nodiscard]] std::int32_t GetExitValue() const;

  public:
    fa::string shortName;
    fa::string longName;
    std::int32_t exitValue;
  };
} // namespace moho
