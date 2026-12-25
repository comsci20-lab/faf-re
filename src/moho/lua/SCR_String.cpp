// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/lua/SCR_String.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/lua/CScrLuaInitForm.h"

#include "scfa/core/containers/String.h"
#include "scfa/core/streams/BinaryReader.h"
#include "scfa/core/streams/MemBufferStream.h"
#include "lua/LuaObject.h"
#include "moho/lua/CScrLuaBinder.h"
#include "moho/misc/FileWaitHandleSet.h"
#include "moho/sim/FafGameVersion.h"

namespace
{
  constexpr const char* kXtoiHelpText = "int STR_xtoi(string) - converts a hexidecimal string to an integer";
  constexpr const char* kItoxHelpText = "string STR_itox(int) - converts an integer into a hexidecimal string";
  constexpr const char* kUtf8LenHelpText =
    "int STR_Utf8Len(string) - return the number of characters in a UTF-8 string";
  constexpr const char* kUtf8SubStringHelpText =
    "string STR_Utf8SubString(string, start, count) - return a substring from start to count";
  constexpr const char* kGetTokensHelpText = "table STR_GetTokens(string,delimiter)";
  constexpr const char* kExistsHelpText = "exists(name) -> bool -- returns true if the given resource file exists";
  constexpr const char* kGetVersionHelpText = "GetVersion() -> string";

} // namespace

/**
 * Drops the source string into a 256-byte initial MemBufferStream, wraps that stream in a BinaryReader, and forwards to
 * SCR_FromByteStream so the caller receives a fully populated LuaObject. Lifetime is managed by RAII.
 */
LuaPlus::LuaObject* moho::SCR_FromString(
  LuaPlus::LuaObject* const outObject,
  const fa::string& source,
  LuaPlus::LuaState* const state
)
{
  scfa::MemBufferStream stream{0x100u};
  stream.Write(source.c_str(), source.size());

  scfa::BinaryReader reader{&stream};
  outObject->SCR_FromByteStream(*outObject, state, &reader);
  return outObject;
}

/**
 * Unwraps raw Lua callback context and forwards to `cfunc_STR_xtoiL`.
 */
int moho::cfunc_STR_xtoi(
  lua_State* const luaContext
)
{
  return cfunc_STR_xtoiL(moho::SCR_ResolveBindingState(luaContext));
}

/**
 * Converts one hexadecimal string argument to a numeric value.
 */
int moho::cfunc_STR_xtoiL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kXtoiHelpText);

  LuaPlus::LuaStackObject sourceArgument(state, 1);
  const char* const sourceText = lua_tostring(state->m_state, 1);
  if (sourceText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&sourceArgument, "string");
  }

  lua_pushnumber(state->m_state, static_cast<float>(scfa::STR_Xtoi(sourceText)));
  (void)lua_gettop(state->m_state);
  return 1;
}

/**
 * Publishes the global Lua binder definition for `STR_xtoi`.
 */
moho::CScrLuaInitForm* moho::func_STR_xtoi_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_CoreLuaInitSet(), "STR_xtoi", &moho::cfunc_STR_xtoi, nullptr, "<global>", kXtoiHelpText
  );
  return &binder;
}

/**
 * Startup thunk that forwards registration to `func_STR_xtoi_LuaFuncDef`.
 */
moho::CScrLuaInitForm* moho::register_STR_xtoi_LuaFuncDef()
{
  return func_STR_xtoi_LuaFuncDef();
}

/**
 * Unwraps raw Lua callback context and forwards to `cfunc_STR_itoxL`.
 */
int moho::cfunc_STR_itox(
  lua_State* const luaContext
)
{
  return cfunc_STR_itoxL(moho::SCR_ResolveBindingState(luaContext));
}

/**
 * Validates one integer-like Lua arg and pushes its uppercase hexadecimal
 * string representation.
 */
int moho::cfunc_STR_itoxL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kItoxHelpText);

  LuaPlus::LuaStackObject valueArgument(state, 1);
  if (lua_type(state->m_state, 1) != LUA_TNUMBER) {
    LuaPlus::LuaStackObject::TypeError(&valueArgument, "integer");
  }

  const double numericValue = lua_tonumber(state->m_state, 1);
  const fa::string hexText = scfa::STR_Printf("%X", static_cast<int>(numericValue));
  lua_pushstring(state->m_state, hexText.c_str());
  return 1;
}

/**
 * Publishes the global Lua binder definition for `STR_itox`.
 */
moho::CScrLuaInitForm* moho::func_STR_itox_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_CoreLuaInitSet(), "STR_itox", &moho::cfunc_STR_itox, nullptr, "<global>", kItoxHelpText
  );
  return &binder;
}

/**
 * Startup thunk that forwards registration to `func_STR_itox_LuaFuncDef`.
 */
moho::CScrLuaInitForm* moho::register_STR_itox_LuaFuncDef()
{
  return func_STR_itox_LuaFuncDef();
}

/**
 * Unwraps raw Lua callback context and forwards to `cfunc_STR_Utf8LenL`.
 */
int moho::cfunc_STR_Utf8Len(
  lua_State* const luaContext
)
{
  return cfunc_STR_Utf8LenL(moho::SCR_ResolveBindingState(luaContext));
}

/**
 * Returns UTF-8 codepoint count for one input string.
 */
int moho::cfunc_STR_Utf8LenL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kUtf8LenHelpText);

  LuaPlus::LuaStackObject sourceArgument(state, 1);
  const char* const sourceText = lua_tostring(state->m_state, 1);
  if (sourceText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&sourceArgument, "string");
  }

  lua_pushnumber(state->m_state, static_cast<float>(scfa::STR_Utf8Len(sourceText)));
  (void)lua_gettop(state->m_state);
  return 1;
}

/**
 * Publishes the global Lua binder definition for `STR_Utf8Len`.
 */
moho::CScrLuaInitForm* moho::func_STR_Utf8Len_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_CoreLuaInitSet(), "STR_Utf8Len", &moho::cfunc_STR_Utf8Len, nullptr, "<global>", kUtf8LenHelpText
  );
  return &binder;
}

/**
 * Startup thunk that forwards registration to `func_STR_Utf8Len_LuaFuncDef`.
 */
moho::CScrLuaInitForm* moho::register_STR_Utf8Len_LuaFuncDef()
{
  return func_STR_Utf8Len_LuaFuncDef();
}

/**
 * Unwraps raw Lua callback context and forwards to `cfunc_STR_Utf8SubStringL`.
 */
int moho::cfunc_STR_Utf8SubString(
  lua_State* const luaContext
)
{
  return cfunc_STR_Utf8SubStringL(moho::SCR_ResolveBindingState(luaContext));
}

/**
 * Validates `(string, start, count)` Lua args, returns the UTF-8 substring
 * at one-based `start` for `count` codepoints.
 */
int moho::cfunc_STR_Utf8SubStringL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 3, kUtf8SubStringHelpText);

  const LuaPlus::LuaStackObject countArgument(state, 3);
  const int count = countArgument.GetInteger();

  const LuaPlus::LuaStackObject startArgument(state, 2);
  const int start = startArgument.GetInteger();

  const LuaPlus::LuaStackObject sourceArgument(state, 1);
  const char* const sourceText = sourceArgument.GetString();

  const fa::string substring = scfa::STR_Utf8SubString(sourceText, start - 1, count);
  lua_pushstring(state->m_state, substring.c_str());
  return 1;
}

/**
 * Publishes the global Lua binder definition for `STR_Utf8SubString`.
 */
moho::CScrLuaInitForm* moho::func_STR_Utf8SubString_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_CoreLuaInitSet(),
    "STR_Utf8SubString",
    &moho::cfunc_STR_Utf8SubString,
    nullptr,
    "<global>",
    kUtf8SubStringHelpText
  );
  return &binder;
}

/**
 * Startup thunk that forwards registration to `func_STR_Utf8SubString_LuaFuncDef`.
 */
moho::CScrLuaInitForm* moho::register_STR_Utf8SubString_LuaFuncDef()
{
  return func_STR_Utf8SubString_LuaFuncDef();
}

/**
 * Unwraps raw Lua callback context and forwards to `cfunc_STR_GetTokensL`.
 */
int moho::cfunc_STR_GetTokens(
  lua_State* const luaContext
)
{
  return cfunc_STR_GetTokensL(moho::SCR_ResolveBindingState(luaContext));
}

/**
 * Splits one input string by delimiter and returns a Lua table of tokens.
 */
int moho::cfunc_STR_GetTokensL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kGetTokensHelpText);

  LuaPlus::LuaStackObject sourceArgument(state, 1);
  const char* const sourceText = lua_tostring(state->m_state, 1);
  if (sourceText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&sourceArgument, "string");
  }

  LuaPlus::LuaStackObject delimiterArgument(state, 2);
  const char* const delimiterText = lua_tostring(state->m_state, 2);
  if (delimiterText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&delimiterArgument, "string");
  }

  fa::vector<fa::string> tokens{};
  scfa::STR_GetTokens(sourceText, delimiterText, tokens);

  LuaPlus::LuaObject tokenTable;
  tokenTable.AssignNewTable(state, static_cast<int>(tokens.size()), 0);

  int tokenIndex = 0;
  for (const fa::string& token : tokens) {
    tokenTable.SetString(tokenIndex++, token.c_str());
  }

  tokenTable.PushStack(state);
  return 1;
}

/**
 * Publishes the global Lua binder definition for `STR_GetTokens`.
 */
moho::CScrLuaInitForm* moho::func_STR_GetTokens_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_CoreLuaInitSet(), "STR_GetTokens", &moho::cfunc_STR_GetTokens, nullptr, "<global>", kGetTokensHelpText
  );
  return &binder;
}

/**
 * Startup thunk that forwards registration to `func_STR_GetTokens_LuaFuncDef`.
 */
moho::CScrLuaInitForm* moho::register_STR_GetTokens_LuaFuncDef()
{
  return func_STR_GetTokens_LuaFuncDef();
}

/**
 * Builds the fixed engine version string used by Lua and console callbacks.
 */
fa::string moho::GetEngineVersion()
{
  // The build the engine reports is the FAF game version the FAF client stamps
  // into the exe (0xEFB / 3835 in the target binary). This engine carries the
  // engine patches up to `kFafGameVersionLatest`, so it reports that.
  return scfa::STR_Printf("%1.1f.%i", 1.5, kFafGameVersionLatest);
}

/**
 * Unwraps raw Lua callback context and forwards to `cfunc_existsL`.
 */
int moho::cfunc_exists(
  lua_State* const luaContext
)
{
  return cfunc_existsL(moho::SCR_ResolveBindingState(luaContext));
}

/**
 * Returns Lua boolean indicating whether a resource path exists.
 */
int moho::cfunc_existsL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kExistsHelpText);

  LuaPlus::LuaStackObject sourceArgument(state, 1);
  const char* const sourcePath = lua_tostring(state->m_state, 1);
  if (sourcePath == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&sourceArgument, "string");
  }

  const moho::FWaitHandleSet* const waitHandleSet = moho::FILE_GetWaitHandleSet();
  const bool exists = waitHandleSet != nullptr && waitHandleSet->mHandle != nullptr &&
    waitHandleSet->mHandle->GetFileInfo(sourcePath, nullptr);
  lua_pushboolean(state->m_state, exists ? 1 : 0);
  (void)lua_gettop(state->m_state);
  return 1;
}

/**
 * Publishes the global Lua binder definition for `exists`.
 */
moho::CScrLuaInitForm* moho::func_exists_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_CoreLuaInitSet(), "exists", &moho::cfunc_exists, nullptr, "<global>", kExistsHelpText
  );
  return &binder;
}

/**
 * Startup thunk that forwards registration to `func_exists_LuaFuncDef`.
 */
moho::CScrLuaInitForm* moho::register_exists_LuaFuncDef()
{
  return func_exists_LuaFuncDef();
}

/**
 * Unwraps raw Lua callback context and forwards to `cfunc_GetVersionL`.
 */
int moho::cfunc_GetVersion(
  lua_State* const luaContext
)
{
  return cfunc_GetVersionL(moho::SCR_ResolveBindingState(luaContext));
}

/**
 * Pushes one engine-version string and returns it.
 */
int moho::cfunc_GetVersionL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 0, kGetVersionHelpText);

  const fa::string engineVersion = GetEngineVersion();
  lua_pushstring(state->m_state, engineVersion.c_str());
  (void)lua_gettop(state->m_state);
  return 1;
}

/**
 * Publishes the global Lua binder definition for `GetVersion`.
 */
moho::CScrLuaInitForm* moho::func_GetVersion_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_CoreLuaInitSet(), "GetVersion", &moho::cfunc_GetVersion, nullptr, "<global>", kGetVersionHelpText
  );
  return &binder;
}

/**
 * Startup thunk that forwards registration to `func_GetVersion_LuaFuncDef`.
 */
moho::CScrLuaInitForm* moho::register_GetVersion_LuaFuncDef()
{
  return func_GetVersion_LuaFuncDef();
}

namespace
{
  /**
   * Drives this file's Lua binder registrations.
   *
   * Nothing in this tree reproduces that array, so a thunk that no source line
   * names is simply never run - the binder is never constructed, the form never
   * joins its init-form set, and the global it publishes is missing at runtime
   * with no diagnostic beyond FAF's own "access to nonexistent global
   * variable".
   *
   * This object is that call, and it is also the source-level invocation
   * that keeps the thunks out of the linker's dead-strip.
   */
  struct SCRStringLuaBinderBootstrap
  {
    SCRStringLuaBinderBootstrap()
    {
      (void)::moho::register_STR_xtoi_LuaFuncDef();
      (void)::moho::register_STR_itox_LuaFuncDef();
      (void)::moho::register_STR_Utf8Len_LuaFuncDef();
      (void)::moho::register_STR_Utf8SubString_LuaFuncDef();
      (void)::moho::register_STR_GetTokens_LuaFuncDef();
      (void)::moho::register_exists_LuaFuncDef();
      (void)::moho::register_GetVersion_LuaFuncDef();
    }
  };

  const SCRStringLuaBinderBootstrap gSCRStringLuaBinderBootstrap{};
} // namespace
