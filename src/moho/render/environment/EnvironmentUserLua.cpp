// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: the interface's Lua functions of the map environment
// (docs/modding/MAP_ENVIRONMENT.md). They read and write the renderer's state, so only the game builds this file.

#include <algorithm>

#include "lua/LuaObject.h"
#include "moho/lua/CScrLuaBinder.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "moho/render/Weather.h"
#include "moho/render/environment/Environment.h"
#include "moho/render/environment/EnvironmentLua.h"

namespace
{
  using moho::Environment;
  namespace environment = moho::environment;

  int UserSet(
    lua_State* const luaContext
  )
  {
    LuaPlus::LuaState* const state = moho::SCR_ResolveBindingState(luaContext);
    if (state == nullptr || state->m_state == nullptr) {
      return 0;
    }
    environment::Spec spec;
    if (environment::ReadSpecArgument(state->m_state, "interface", spec)) {
      Environment::Get().SetUserSpec(spec);
    }
    return 0;
  }

  int UserReset(
    lua_State* const
  )
  {
    Environment::Get().ResetUserSpec();
    return 0;
  }

  int UserGet(
    lua_State* const luaContext
  )
  {
    LuaPlus::LuaState* const state = moho::SCR_ResolveBindingState(luaContext);
    if (state == nullptr || state->m_state == nullptr) {
      return 0;
    }
    lua_State* const L = state->m_state;
    const Environment& now = Environment::Get();
    const auto set = [L](const char* const key, const double value) {
      lua_pushstring(L, key);
      lua_pushnumber(L, static_cast<lua_Number>(value));
      lua_settable(L, -3);
    };
    lua_newtable(L);
    set("hour", now.Hour());
    set("daylight", now.Daylight());
    lua_pushstring(L, "timeRuns");
    lua_pushboolean(L, now.TimeRuns() ? 1 : 0);
    lua_settable(L, -3);
    lua_pushstring(L, "night");
    lua_pushboolean(L, now.TimeRuns() && now.Daylight() < 0.5f ? 1 : 0);
    lua_settable(L, -3);
    static constexpr const char* kNames[4] = {"clear", "rain", "snow", "storm"};
    lua_pushstring(L, "weather");
    lua_pushstring(L, kNames[std::clamp(now.WeatherKind(moho::ren_Weather), 0, 3)]);
    lua_settable(L, -3);
    set("weatherAmount", now.WeatherAmount(moho::ren_Weather));
    set("fogDensity", now.FogDensity());
    set("haze", now.Haze());
    set("exposureGain", now.ExposureGain());
    set("exposureKey", now.ExposureKey());
    lua_pushstring(L, "mapFile");
    lua_pushboolean(L, now.HasMapFile() ? 1 : 0);
    lua_settable(L, -3);
    lua_pushstring(L, "asked");
    environment::PushSpec(L, now.Asked());
    lua_settable(L, -3);
    return 1;
  }

  struct EnvironmentUserLuaBootstrap
  {
    EnvironmentUserLuaBootstrap()
    {
      static moho::CScrLuaBinder userSet(
        moho::SCR_UserLuaInitSet(), "SetEnvironment", &UserSet, nullptr, "<global>", environment::kSetEnvironmentHelp
      );
      static moho::CScrLuaBinder userReset(
        moho::SCR_UserLuaInitSet(),
        "ResetEnvironment",
        &UserReset,
        nullptr,
        "<global>",
        environment::kResetEnvironmentHelp
      );
      static moho::CScrLuaBinder userGet(
        moho::SCR_UserLuaInitSet(), "GetEnvironment", &UserGet, nullptr, "<global>", environment::kGetEnvironmentHelp
      );
    }
  };

  EnvironmentUserLuaBootstrap gEnvironmentUserLuaBootstrap;
} // namespace
