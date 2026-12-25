// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <exception>

#include "legacy/exceptions/StdExcept.h"
#include "lua/LuaPrimitives.h"

namespace lua
{
  // A simulation entity cannot be published without its script object. This exception
  // crosses script protection boundaries to the simulation driver's failed-beat handler.
  class EntityFactoryOutOfMemory final : public std::exception
  {
  public:
    const char* what() const noexcept override
    {
      return "out of Lua memory while creating a simulation entity";
    }
  };

  /**
   * C++ exception thrown by the Lua runtime when an error condition occurs.
   * Wraps the Lua error message and stores the originating `lua_State*` and
   * numeric error code.
   */
  class lua_Error : public fa::runtime_error
  {
  public:
    /**
     * Constructs a `lua_Error` from an error message string, stores the originating `lua_State` and numeric error code.
     * Inherits message storage from `fa::runtime_error`.
     */
    lua_Error(lua_State* lua_state, int errcode, const char* err);

    /**
     * Constructs a `lua_Error` whose message is whatever string sits on top of the Lua stack - the form the error
     * machinery uses once a handler has already produced the text.
     */
    lua_Error(lua_State* lua_state, int errcode);

    /**
     * Copy-constructs one Lua error payload, preserving the source runtime
     * error text plus `L` and `code` lanes.
     */
    lua_Error(const lua_Error& error);

    /**
     * Destroys one base Lua error payload by delegating to the inherited
     * `fa::runtime_error` destruction lane.
     */
    ~lua_Error() override;

    lua_State* L; // originating lua state
    int code;     // numeric lua error code (e.g. LUA_ERRMEM, LUA_ERRRUN)
  };

  // The constructor confirms both, either side of the vtable store.
} // namespace lua

/**
 * Specialized Lua memory-allocation exception lane used by `luaM_realloc`
 * throw paths.
 */
class lua_MemError : public lua::lua_Error
{
public:
  /**
   * Copy-constructs one memory-error lane from an existing Lua error payload
   * and installs the derived `lua_MemError` vtable.
   */
  lua_MemError(const lua::lua_Error& error);

  /**
   * Destroys one `lua_MemError` object and releases exception storage through
   * the usual C++ virtual-destruction path.
   */
  ~lua_MemError() override;
};

/**
 * Runtime-error exception lane used by Lua protected-call failure paths.
 */
class lua_RuntimeError : public lua::lua_Error
{
public:
  /**
   * Copy-constructs one runtime-error lane from an existing Lua error payload
   * and installs the derived `lua_RuntimeError` vtable.
   */
  lua_RuntimeError(const lua::lua_Error& error);

  /**
   * Destroys one `lua_RuntimeError` object and releases exception storage
   * through the normal scalar-deleting destructor path.
   */
  ~lua_RuntimeError() override;
};

/**
 * Secondary error lane used when Lua error handling itself faults.
 */
class lua_ErrorError : public lua::lua_Error
{
public:
  /**
   * Copy-constructs one error-error lane from an existing Lua error payload
   * and installs the derived `lua_ErrorError` vtable.
   */
  lua_ErrorError(const lua::lua_Error& error);

  /**
   * Destroys one `lua_ErrorError` object and releases exception storage
   * through the normal scalar-deleting destructor path.
   */
  ~lua_ErrorError() override;
};

class lua_SyntaxError : public lua::lua_Error
{
public:
  /**
   * Copies an existing Lua error payload into a syntax-error exception object
   * and installs the derived vtable.
   */
  lua_SyntaxError(const lua::lua_Error& error);

  /**
   * Destroys one `lua_SyntaxError` object and releases exception storage
   * through the normal scalar-deleting destructor path.
   */
  ~lua_SyntaxError() override;
};
