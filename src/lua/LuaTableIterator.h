// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "LuaObject.h"

namespace LuaPlus
{
  class LuaTableIterator
  {
  public:
    LuaObject* m_tableObj;
    LuaObject m_keyObj;
    LuaObject m_valueObj;
    bool m_isDone;

    /**
     * Binds one table-object iterator view, initializes key/value lane
     * wrappers, and optionally resets to the first `(key, value)` pair.
     */
    LuaTableIterator(LuaObject* tableObj, int doReset);
    LuaTableIterator(
      LuaObject& tableObj,
      int doReset
    )
      : LuaTableIterator(&tableObj, doReset)
    {}
    LuaTableIterator(
      const LuaObject& tableObj,
      int doReset
    )
      : LuaTableIterator(const_cast<LuaObject*>(&tableObj), doReset)
    {}

    /**
     * Destroys iterator-owned key/value object wrappers.
     */
    ~LuaTableIterator();

    /**
     * Resets iteration to the first table entry and updates `m_isDone`.
     */
    bool Reset();

    /**
     * Reports whether the iterator currently references a live entry.
     */
    [[nodiscard]]
    bool IsValid() const;

    /**
     * Boolean validity conversion for iterator loops.
     */
    explicit operator bool() const;

    /**
     * Advances to the next table entry and updates done-state when exhausted.
     */
    bool Next();

    /**
     * Advances to the next table entry and returns this iterator.
     */
    LuaTableIterator& operator++();

    /**
     * Returns the current key object; throws when iteration is exhausted.
     */
    [[nodiscard]]
    LuaObject& GetKey();

    /**
     * Returns the current value object; throws when iteration is exhausted.
     */
    [[nodiscard]]
    LuaObject& GetValue();
  };
} // namespace LuaPlus
