// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "legacy/containers/String.h"

namespace moho
{
  class ScrBreakpoint
  {
  public:
    ScrBreakpoint();

    /**
     * Initializes one breakpoint with enabled-state lane set true, copies the
     * name string, and stores the line lane.
     */
    ScrBreakpoint(const fa::string& breakpointName, int lineNumber);

    /**
     * Resets breakpoint name storage to empty SSO state.
     */
    virtual ~ScrBreakpoint();

    /**
     * Serializes breakpoint state into `enabled|disabled:line:name`.
     */
    [[nodiscard]] fa::string AsString() const;

    /**
     * Parses one serialized `enabled:line:name` string and applies parsed
     * state when all three lanes are present.
     */
    void FromString(const fa::string& serializedBreakpoint);

  public:
    bool enabled;
    fa::string name;
    int line;
  };
} // namespace moho
