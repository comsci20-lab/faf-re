// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "LuaTableIterator.h"

#include "LuaAssertion.h"

using namespace LuaPlus;

namespace
{
  [[nodiscard]]
  bool LuaTableIteratorNext(
    LuaState* const state,
    LuaObject* const tableObj,
    LuaObject* const keyObj,
    LuaObject* const valueObj
  )
  {
    if (state == nullptr || tableObj == nullptr || keyObj == nullptr || valueObj == nullptr) {
      return false;
    }
    return LuaPlusH_next(state, tableObj, keyObj, valueObj) != 0;
  }

  [[noreturn]]
  void ThrowInvalidIteratorState()
  {
    throw LuaAssertion("IsValid()");
  }
} // namespace

LuaTableIterator::LuaTableIterator(
  LuaObject* const tableObj,
  const int doReset
)
  : m_tableObj(tableObj)
  , m_keyObj(tableObj != nullptr ? tableObj->m_state : nullptr)
  , m_valueObj(tableObj != nullptr ? tableObj->m_state : nullptr)
  , m_isDone(false)
{
  if (m_tableObj == nullptr || !m_tableObj->IsTable()) {
    if (m_tableObj != nullptr) {
      m_tableObj->TypeError("iterate");
    }
    m_isDone = true;
    return;
  }

  if (doReset != 0) {
    m_keyObj.AssignNil(m_tableObj->m_state);
    if (!LuaTableIteratorNext(m_tableObj->m_state, m_tableObj, &m_keyObj, &m_valueObj)) {
      m_isDone = true;
    }
  }
}

LuaTableIterator::~LuaTableIterator() = default;

bool LuaTableIterator::Reset()
{
  if (m_tableObj == nullptr || m_tableObj->m_state == nullptr) {
    m_isDone = true;
    return false;
  }

  m_keyObj.AssignNil(m_tableObj->m_state);
  const bool hasNext = LuaTableIteratorNext(m_tableObj->m_state, m_tableObj, &m_keyObj, &m_valueObj);
  m_isDone = !hasNext;
  return hasNext;
}

bool LuaTableIterator::Next()
{
  if (m_isDone) {
    ThrowInvalidIteratorState();
  }

  if (LuaTableIteratorNext(m_tableObj->m_state, m_tableObj, &m_keyObj, &m_valueObj)) {
    return true;
  }

  m_isDone = true;
  return false;
}

bool LuaTableIterator::IsValid() const
{
  return !m_isDone;
}

LuaTableIterator::operator bool() const
{
  return !m_isDone;
}

LuaTableIterator& LuaTableIterator::operator++()
{
  Next();
  return *this;
}

LuaObject& LuaTableIterator::GetKey()
{
  if (m_isDone) {
    ThrowInvalidIteratorState();
  }
  return m_keyObj;
}

LuaObject& LuaTableIterator::GetValue()
{
  if (m_isDone) {
    ThrowInvalidIteratorState();
  }
  return m_valueObj;
}
