// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/Reflection.h"

/**
 * Global-namespace type-info base providing `GetLexical`/`SetLexical`
 * overrides for `float` values. `floatTypeInfo` inherits from this class and
 * registers the float type in the scfa pre-registration map.
 */
class RFloatType : public scfa::RType
{
public:
  /**
   * Formats the float value referenced by `ref.mObj` using `"%f"` and returns it as an `fa::string`. Pre-allocates 30
   * characters to guarantee sprintf buffer capacity, then trims to the actual output length.
   */
  [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

  /**
   * Parses the lexical string `str` as a float via `atof` and stores the result
   * at `*ref.mObj`. Returns `true` on success.
   */
  bool SetLexical(const scfa::RRef& ref, const char* str) const override;
};

/**
 * Global-namespace concrete registration class for the `float` scalar type.
 * Inherits `GetLexical`/`SetLexical` from `RFloatType` and registers
 * `this` under `float RTTI Type Descriptor` in the scfa pre-registration map.
 */
class floatTypeInfo : public RFloatType
{
public:
  /**
   * Calls `scfa::RType::RType()`, registers `this` under `typeid(float)` in the
   * scfa pre-registration map.
   */
  floatTypeInfo();

  /**
   * Returns the reflection type label `"float"`.
   */
  [[nodiscard]] const char* GetName() const override;

  /**
   * Sets `mSize = sizeof(float)` and calls `Finish()` to finalize the type
   * descriptor.
   */
  void Init() override;
};

/**
 * Constructs the process-lifetime `floatTypeInfo` singleton, which registers `typeid(float)` in the reflection
 * pre-registration map, and installs its teardown hook.
 */
void register_floatTypeInfoStartup();
