// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/lua/CScrLuaBaseClassSpec.h"

namespace moho
{
  /**
   * Initializes a "base" class specification form and wires both class factories.
   */
  CScrLuaBaseClassSpec::CScrLuaBaseClassSpec(
    CScrLuaInitFormSet& set,
    CScrLuaObjectFactory* derivedClassFactory,
    CScrLuaObjectFactory* baseClassFactory,
    const char* groupName,
    const char* docString
  )
    : CScrLuaInitForm(set, "base", groupName, docString)
    , mDerivedClassFactory(derivedClassFactory)
    , mBaseClassFactory(baseClassFactory)
  {}

  /**
   * Copy-constructs base-class spec metadata and factory pointers.
   */
  CScrLuaBaseClassSpec::CScrLuaBaseClassSpec(
    const CScrLuaBaseClassSpec& other
  )
    : CScrLuaInitForm(other)
    , mDerivedClassFactory(other.mDerivedClassFactory)
    , mBaseClassFactory(other.mBaseClassFactory)
  {}

  /**
   * Pushes the base class table into the derived class table at index GetN()+1.
   */
  void CScrLuaBaseClassSpec::Run(
    LuaPlus::LuaState* const state
  )
  {
    LuaPlus::LuaObject derivedClassTable = mDerivedClassFactory->Get(state);
    LuaPlus::LuaObject baseClassTable = mBaseClassFactory->Get(state);
    derivedClassTable.SetObject(derivedClassTable.GetN() + 1, baseClassTable);
  }
} // namespace moho
