// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "lua/LuaRuntimeTypes.h"

class TStringTypeInfo : public scfa::RType
{
public:
  /**
   * Constructs the TString runtime type descriptor and preregisters it with
   * reflection registry using `typeid(TString)`.
   */
  TStringTypeInfo();

  [[nodiscard]] const char* GetName() const override;

  void Init() override;
};
static_assert(sizeof(TStringTypeInfo) == sizeof(scfa::RType), "TStringTypeInfo size must match scfa::RType");

class TableTypeInfo : public scfa::RType
{
public:
  /**
   * Constructs the table runtime type descriptor and preregisters it with
   * reflection registry using `typeid(Table)`.
   */
  TableTypeInfo();

  [[nodiscard]] const char* GetName() const override;

  void Init() override;
};
static_assert(sizeof(TableTypeInfo) == sizeof(scfa::RType), "TableTypeInfo size must match scfa::RType");

class LClosureTypeInfo : public scfa::RType
{
public:
  /**
   * Constructs the closure runtime type descriptor and preregisters it with
   * reflection registry using `typeid(LClosure)`.
   */
  LClosureTypeInfo();

  [[nodiscard]] const char* GetName() const override;

  void Init() override;
};
static_assert(sizeof(LClosureTypeInfo) == sizeof(scfa::RType), "LClosureTypeInfo size must match scfa::RType");

class UpValTypeInfo : public scfa::RType
{
public:
  /**
   * Constructs the upvalue runtime type descriptor and preregisters it with
   * reflection registry using `typeid(UpVal)`.
   */
  UpValTypeInfo();

  [[nodiscard]] const char* GetName() const override;

  void Init() override;
};
static_assert(sizeof(UpValTypeInfo) == sizeof(scfa::RType), "UpValTypeInfo size must match scfa::RType");

class ProtoTypeInfo : public scfa::RType
{
public:
  /**
   * Constructs the proto runtime type descriptor and preregisters it with
   * reflection registry using `typeid(Proto)`.
   */
  ProtoTypeInfo();

  [[nodiscard]] const char* GetName() const override;

  void Init() override;
};
static_assert(sizeof(ProtoTypeInfo) == sizeof(scfa::RType), "ProtoTypeInfo size must match scfa::RType");

class lua_StateTypeInfo : public scfa::RType
{
public:
  /**
   * Constructs the C lua_State runtime type descriptor and preregisters it with
   * reflection registry using `typeid(lua_State)`.
   */
  lua_StateTypeInfo();

  [[nodiscard]] const char* GetName() const override;

  void Init() override;
};
static_assert(sizeof(lua_StateTypeInfo) == sizeof(scfa::RType), "lua_StateTypeInfo size must match scfa::RType");

class UdataTypeInfo : public scfa::RType
{
public:
  /**
   * Constructs the Udata runtime type descriptor and preregisters it with
   * reflection registry using `typeid(Udata)`.
   */
  UdataTypeInfo();

  [[nodiscard]] const char* GetName() const override;

  void Init() override;
};
static_assert(sizeof(UdataTypeInfo) == sizeof(scfa::RType), "UdataTypeInfo size must match scfa::RType");

/**
 * Constructs the process-lifetime `TStringTypeInfo` singleton so its
 * constructor can pre-register its typeid, then arms teardown.
 */
void register_TStringTypeInfoStartup();

/**
 * Constructs the process-lifetime `TableTypeInfo` singleton so its
 * constructor can pre-register its typeid, then arms teardown.
 */
void register_TableTypeInfoStartup();

/**
 * Constructs the process-lifetime `LClosureTypeInfo` singleton so its
 * constructor can pre-register its typeid, then arms teardown.
 */
void register_LClosureTypeInfoStartup();

/**
 * Constructs the process-lifetime `UpValTypeInfo` singleton so its
 * constructor can pre-register its typeid, then arms teardown.
 */
void register_UpValTypeInfoStartup();

/**
 * Constructs the process-lifetime `ProtoTypeInfo` singleton so its
 * constructor can pre-register its typeid, then arms teardown.
 */
void register_ProtoTypeInfoStartup();

/**
 * Constructs the process-lifetime `lua_StateTypeInfo` singleton so its
 * constructor can pre-register its typeid, then arms teardown.
 */
void register_lua_StateTypeInfoStartup();

/**
 * Constructs the process-lifetime `UdataTypeInfo` singleton so its
 * constructor can pre-register its typeid, then arms teardown.
 */
void register_UdataTypeInfoStartup();
