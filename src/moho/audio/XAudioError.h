// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <stdexcept>

namespace moho
{
  class XAudioError : public std::runtime_error
  {
  public:
    using std::runtime_error::runtime_error;

    /**
     * Runs deleting-style teardown inherited from `std::runtime_error`.
     */
    ~XAudioError() override;
  };

} // namespace moho
