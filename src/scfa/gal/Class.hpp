// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace scfa::gal
{
  class Class
  {
  public:
    /**
     * Initializes one abstract `gal::Class` base lane by installing the class
     * vtable.
     */
    Class();

    /**
     * Owns the scalar-deleting destructor thunk for gal::Class instances.
     */
    virtual ~Class();
  };
} // namespace scfa::gal
