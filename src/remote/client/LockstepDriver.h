// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation, server mode (plan WP11): which lockstep driver
// a session runs on.

namespace moho
{
  class ISTIDriver;
}

namespace scfa::remote::client
{
  /**
   * `driver` itself, or the lockstep driver a loopback remote driver stands in for the server with: for engine code
   * that reaches into `CSimDriver` itself (cfunc_SetFocusArmySim), which under /loopback means the stand-in.
   */
  [[nodiscard]] moho::ISTIDriver* LockstepDriverOf(moho::ISTIDriver* driver) noexcept;
} // namespace scfa::remote::client
