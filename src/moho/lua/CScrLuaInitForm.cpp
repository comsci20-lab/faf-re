// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/lua/CScrLuaInitForm.h"

#include <algorithm>
#include <cstring>
#include <string_view>

#include "scfa/core/containers/String.h"
#include "scfa/core/utils/Logging.h"
#include "legacy/containers/Vector.h"
#include "lua/LuaRuntimeTypes.h"

namespace
{
  struct LuaDocEntry
  {
    fa::string mGroupName;
    fa::string mDocString;
    fa::string mName;
  };

  [[nodiscard]] bool LessText(
    const fa::string& lhs,
    const fa::string& rhs
  )
  {
    return std::string_view(lhs.c_str()) < std::string_view(rhs.c_str());
  }

  [[nodiscard]] bool LessEntry(
    const LuaDocEntry& lhs,
    const LuaDocEntry& rhs
  )
  {
    if (lhs.mGroupName == rhs.mGroupName) {
      if (lhs.mDocString == rhs.mDocString) {
        return LessText(lhs.mName, rhs.mName);
      }
      return LessText(lhs.mDocString, rhs.mDocString);
    }
    return LessText(lhs.mGroupName, rhs.mGroupName);
  }
} // namespace

namespace moho
{
  /**
   * Resolves LuaPlus wrapper state pointer from raw `lua_State` callback lane.
   */
  LuaPlus::LuaState* SCR_ResolveBindingState(
    lua_State* const luaContext
  ) noexcept
  {
    return luaContext ? luaContext->stateUserData : nullptr;
  }

  /**
   * Returns first init-form set whose name exactly matches `setName`.
   */
  CScrLuaInitFormSet* SCR_FindLuaInitFormSet(
    const char* const setName
  ) noexcept
  {
    if (setName == nullptr) {
      return nullptr;
    }

    for (CScrLuaInitFormSet* set = CScrLuaInitFormSet::GetFirst(); set != nullptr; set = set->GetNext()) {
      if (set->mSetName != nullptr && std::strcmp(set->mSetName, setName) == 0) {
        return set;
      }
    }

    return nullptr;
  }

  CScrLuaInitFormSet* CScrLuaInitFormSet::sSets = nullptr;

  /**
   * Initializes the set name and inserts this set into the global set list.
   */
  CScrLuaInitFormSet::CScrLuaInitFormSet(
    const char* const setName
  )
    : mSetName(setName)
    , mNextSet(sSets)
  {
    sSets = this;
  }

  /**
   * Returns the current head set pointer for Lua init form registration.
   */
  CScrLuaInitFormSet* CScrLuaInitFormSet::GetFirst()
  {
    return sSets;
  }

  /**
   * Returns the linked-list successor set.
   */
  CScrLuaInitFormSet* CScrLuaInitFormSet::GetNext()
  {
    return mNextSet;
  }

  /**
   * Performs a direct field copy of the 4-word set record.
   */
  CScrLuaInitFormSet& CScrLuaInitFormSet::operator=(
    const CScrLuaInitFormSet& other
  )
  {
    mSetName = other.mSetName;
    mForms = other.mForms;
    mRegistered = other.mRegistered;
    mNextSet = other.mNextSet;
    return *this;
  }

  /**
   * Inserts an init form at the head of this set.
   */
  void CScrLuaInitFormSet::AddInit(
    CScrLuaInitForm* const form
  )
  {
    form->mNextInSet = mForms;
    mForms = form;
  }

  /**
   * Marks this set as registered and runs every linked init form.
   */
  void CScrLuaInitFormSet::RunInits(
    LuaPlus::LuaState* const state
  )
  {
    mRegistered = 1;
    for (CScrLuaInitForm* form = mForms; form; form = form->mNextInSet) {
      form->Run(state);
    }
  }

  /**
   * Emits Lua binding docs grouped by group/doc/name with nested scfa log contexts.
   */
  void CScrLuaInitFormSet::DumpDocs()
  {
    fa::vector<LuaDocEntry> entries;

    for (CScrLuaInitForm* form = mForms; form; form = form->mNextInSet) {
      if (!form->GetName() || !form->GetGroupName() || !form->GetDocString()) {
        continue;
      }

      entries.push_back(
        LuaDocEntry{
          fa::string(form->GetGroupName()),
          fa::string(form->GetDocString()),
          fa::string(form->GetName()),
        }
      );
    }

    std::sort(entries.begin(), entries.end(), LessEntry);

    const char* const setName = mSetName ? mSetName : "";
    scfa::ScopedLogContext setScope(setName);

    std::size_t index = 0;
    while (index < entries.size()) {
      const fa::string groupName = entries[index].mGroupName;
      const fa::string groupScopeName = scfa::STR_Printf("%s.%s", setName, groupName.c_str());
      scfa::ScopedLogContext groupScope(groupScopeName);

      while (index < entries.size() && entries[index].mGroupName == groupName) {
        scfa::ScopedLogContext docScope(entries[index].mDocString);
        scfa::Logf("%s", entries[index].mName.c_str());
        ++index;
      }
    }
  }

  /**
   * Initializes metadata and links this form into the set head.
   */
  CScrLuaInitForm::CScrLuaInitForm(
    CScrLuaInitFormSet& set,
    const char* name,
    const char* groupName,
    const char* docString
  )
    : mName(name)
    , mGroupName(groupName)
    , mDocString(docString)
  {
    set.AddInit(this);
  }

  /**
   * Copy-constructs the init-form metadata and chain link.
   */
  CScrLuaInitForm::CScrLuaInitForm(
    const CScrLuaInitForm& other
  )
    : mName(other.mName)
    , mGroupName(other.mGroupName)
    , mDocString(other.mDocString)
    , mNextInSet(other.mNextInSet)
  {}

  /**
   * Returns this form's name string pointer.
   */
  const char* CScrLuaInitForm::GetName() const
  {
    return mName;
  }

  /**
   * Returns this form's grouping label pointer.
   */
  const char* CScrLuaInitForm::GetGroupName() const
  {
    return mGroupName;
  }

  /**
   * Returns this form's doc/source string pointer.
   */
  const char* CScrLuaInitForm::GetDocString() const
  {
    return mDocString;
  }
} // namespace moho

moho::CScrLuaInitFormSet& moho::SCR_SimLuaInitSet()
{
  if (CScrLuaInitFormSet* const set = SCR_FindLuaInitFormSet("Sim"); set != nullptr) {
    return *set;
  }

  static CScrLuaInitFormSet fallbackSet("Sim");
  return fallbackSet;
}

moho::CScrLuaInitFormSet& moho::SCR_CoreLuaInitSet()
{
  if (CScrLuaInitFormSet* const set = SCR_FindLuaInitFormSet("Core"); set != nullptr) {
    return *set;
  }

  static CScrLuaInitFormSet fallbackSet("Core");
  return fallbackSet;
}

moho::CScrLuaInitFormSet& moho::SCR_UserLuaInitSet()
{
  if (CScrLuaInitFormSet* const set = SCR_FindLuaInitFormSet("User"); set != nullptr) {
    return *set;
  }

  static CScrLuaInitFormSet fallbackSet("User");
  return fallbackSet;
}
