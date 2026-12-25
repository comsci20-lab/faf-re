// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "moho/lua/CScrLuaInitForm.h"
#include "moho/lua/CScrLuaObjectFactory.h"

namespace moho
{
  class CScrLuaBaseClassSpec : public CScrLuaInitForm
  {
  public:
    /**
     * Creates a base-class spec form with fixed symbol name "base" and two factory references.
     */
    CScrLuaBaseClassSpec(
      CScrLuaInitFormSet& set,
      CScrLuaObjectFactory* derivedClassFactory,
      CScrLuaObjectFactory* baseClassFactory,
      const char* groupName,
      const char* docString
    );

    /**
     * Copy-constructs base-class spec metadata and both factory pointers.
     */
    CScrLuaBaseClassSpec(const CScrLuaBaseClassSpec& other);

    /**
     * Appends the base class object into the derived class base-list table.
     */
    void Run(LuaPlus::LuaState* state) override;

  public:
    CScrLuaObjectFactory* mDerivedClassFactory;
    CScrLuaObjectFactory* mBaseClassFactory;
  };
} // namespace moho
