// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/Reflection.h"

/**
 * Reflection type-info base for `fa::string` (legacy `std::string`)
 * providing `GetLexical`/`SetLexical` overrides. `stringTypeInfo` inherits
 * and registers under `typeid(std::string)`.
 */
class RStringType : public scfa::RType
{
public:
  /**
   * Returns a copy of the string referenced by `ref.mObj`.
   */
  [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

  /**
   * Constructs/assigns the null-terminated `str` into the `fa::string` at
   * `*ref.mObj`. Always returns `true`.
   */
  bool SetLexical(const scfa::RRef& ref, const char* str) const override;

  ~RStringType() override;
};

/**
 * Concrete reflection registration for `std::string`/`fa::string`.
 */
class stringTypeInfo : public RStringType
{
public:
  stringTypeInfo();
  ~stringTypeInfo() override;
  [[nodiscard]] const char* GetName() const override;
  void Init() override;
};

void register_stringTypeInfoStartup();
