// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>

namespace scfa
{
  class RType;
} // namespace scfa

namespace moho
{
  class IAiCommandDispatch
  {
  public:
    /**
     * Initializes one AI-command-dispatch base object with interface vtable
     * ownership.
     */
    IAiCommandDispatch();

    virtual ~IAiCommandDispatch();

  public:
    static scfa::RType* sType;
  };
} // namespace moho
