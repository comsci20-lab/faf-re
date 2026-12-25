// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/Reflection.h"

/**
 * Global-namespace type-info base providing `GetLexical`/`SetLexical`
 * overrides for `bool` values. `boolTypeInfo` inherits from this class and
 * registers the bool type in the scfa pre-registration map.
 */
class RBoolType : public scfa::RType
{
public:
  /**
   * Returns "true" or "false" as an `fa::string` based on the bool value
   * referenced by `ref.mObj`.
   */
  [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

  /**
   * Parses lexical strings "0"/"false"/"no" as false and "1"/"true"/"yes" as true (case-insensitive). Stores the result
   * at `*ref.mObj`. Returns `true` on success, `false` if the string is unrecognized.
   */
  bool SetLexical(const scfa::RRef& ref, const char* str) const override;

  ~RBoolType() override;
};

/**
 * Global-namespace concrete registration class for the `bool` scalar type.
 * Inherits `GetLexical`/`SetLexical` from `RBoolType` and registers `this`
 * under `bool RTTI Type Descriptor` in the scfa pre-registration map.
 */
class boolTypeInfo : public RBoolType
{
public:
  /**
   * Calls `scfa::RType::RType()`, registers `this` under `typeid(bool)` in the
   * scfa pre-registration map.
   */
  boolTypeInfo();

  ~boolTypeInfo() override;

  [[nodiscard]] const char* GetName() const override;

  /**
   * Sets `mSize = 1` and calls `Finish()` to finalize the type descriptor.
   */
  void Init() override;
};

void register_boolTypeInfoStartup();
