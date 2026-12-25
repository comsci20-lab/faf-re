// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "legacy/containers/String.h"
#include "lua/LuaObject.h"

namespace moho
{
  class ScrWatch
  {
  public:
    /**
     * Initializes one watch entry with empty name and nil Lua object payload.
     */
    ScrWatch();

    /**
     * Initializes one watch entry from display-name text and Lua value object.
     */
    ScrWatch(const fa::string& watchName, const LuaPlus::LuaObject& valueObject);

    /**
     * Rebinds one watch object to copied name and Lua value lanes.
     */
    ScrWatch& operator=(const ScrWatch& other);

    /**
     * Releases Lua object ownership and tears down watch name storage.
     */
    virtual ~ScrWatch();

    /**
     * Returns one printable Lua type-name lane for this watch value object.
     */
    [[nodiscard]] fa::string GetType() const;

    /**
     * Formats one printable Lua value lane for this watch entry.
     */
    [[nodiscard]] fa::string GetValue() const;

  public:
    fa::string name;
    LuaPlus::LuaObject obj;
  };
} // namespace moho
