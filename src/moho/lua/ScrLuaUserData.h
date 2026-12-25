// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "lua/LuaObject.h"

namespace moho
{
  /**
   * Added in our engine implementation: the reflected reference a Lua userdata
   * holds, or an empty one for any other value.
   */
  [[nodiscard]] inline scfa::RRef SCR_UserDataRef(
    const LuaPlus::LuaObject& userDataObject
  )
  {
    if (!userDataObject.IsUserData()) {
      return scfa::RRef{};
    }

    return userDataObject.GetUserData();
  }
} // namespace moho
