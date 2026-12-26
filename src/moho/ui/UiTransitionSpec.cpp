// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: the parts of the interface's transitions that need no control or renderer -
// the easing curves and the reading of a transition table from Lua (see UiTransition.h).

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <utility>

#include "lua/LuaObject.h"
#include "moho/ui/UiTransition.h"

namespace moho
{
  float UiEaseValue(
    const UiEase ease,
    const float t
  )
  {
    const float x = std::clamp(t, 0.0f, 1.0f);
    switch (ease) {
    case UiEase::Linear:
      return x;
    case UiEase::In:
      return x * x * x;
    case UiEase::Out: {
      const float u = 1.0f - x;
      return 1.0f - u * u * u;
    }
    case UiEase::InOut:
      return x < 0.5f ? 4.0f * x * x * x : 1.0f - std::pow(-2.0f * x + 2.0f, 3.0f) * 0.5f;
    case UiEase::Back: {
      constexpr float c1 = 1.70158f;
      constexpr float c3 = c1 + 1.0f;
      const float u = x - 1.0f;
      return 1.0f + c3 * u * u * u + c1 * u * u;
    }
    }
    return x;
  }

  // --- Lua ----------------------------------------------------------------------------------------------------

  namespace
  {
    bool TrackField(
      lua_State* const L,
      const int table,
      const char* const key,
      UiTransitionTrack& track,
      std::string& why
    )
    {
      lua_pushstring(L, key);
      lua_rawget(L, table);
      bool ok = true;
      if (lua_isnumber(L, -1)) {
        track.mSet = true;
        track.mFrom = std::nanf(""); // from wherever it is when the transition starts
        track.mTo = static_cast<float>(lua_tonumber(L, -1));
        ok = std::isfinite(track.mTo);
      } else if (lua_istable(L, -1)) {
        const int pair = lua_gettop(L);
        lua_rawgeti(L, pair, 1);
        lua_rawgeti(L, pair, 2);
        if (lua_isnumber(L, -2) && lua_isnumber(L, -1)) {
          track.mSet = true;
          track.mFrom = static_cast<float>(lua_tonumber(L, -2));
          track.mTo = static_cast<float>(lua_tonumber(L, -1));
          ok = std::isfinite(track.mFrom) && std::isfinite(track.mTo);
        } else {
          why = std::string("'") + key + "' must be a number or { from, to }";
          ok = false;
        }
        lua_pop(L, 2);
      } else if (!lua_isnil(L, -1)) {
        why = std::string("'") + key + "' must be a number or { from, to }";
        ok = false;
      }
      lua_pop(L, 1);
      if (!ok && why.empty()) {
        why = std::string("'") + key + "' must be finite"; // a NaN target would never be reached
      }
      return ok;
    }
  } // namespace

  float UiTransitionStep(
    const int frames,
    const float deltaSeconds
  )
  {
    constexpr float kFirstSeconds = 1.0f / 60.0f;
    constexpr float kMostSeconds = 0.1f;
    return frames == 0 ? 0.0f : std::clamp(deltaSeconds, 0.0f, frames == 1 ? kFirstSeconds : kMostSeconds);
  }

  bool UiTransitionSpecFromLua(
    lua_State* const L,
    const int index,
    UiTransitionSpec& spec,
    std::string& why
  )
  {
    const int t = index < 0 ? lua_gettop(L) + index + 1 : index;
    if (!lua_istable(L, t)) {
      why = "a transition must be a table";
      return false;
    }
    spec = UiTransitionSpec{};
    if (
      !TrackField(L, t, "alpha", spec.mAlpha, why) || !TrackField(L, t, "x", spec.mX, why) ||
      !TrackField(L, t, "y", spec.mY, why) || !TrackField(L, t, "scale", spec.mScale, why) ||
      !TrackField(L, t, "scalex", spec.mScaleX, why) || !TrackField(L, t, "scaley", spec.mScaleY, why)
    ) {
      return false;
    }
    // a NaN or infinite length would keep the transition (and a hidden control's drawing) running for good
    bool finite = true;
    const auto number = [&](const char* const key, float& out) {
      lua_pushstring(L, key);
      lua_rawget(L, t);
      if (lua_isnumber(L, -1)) {
        out = static_cast<float>(lua_tonumber(L, -1));
        finite = finite && std::isfinite(out);
      }
      lua_pop(L, 1);
    };
    number("seconds", spec.mSeconds);
    number("delay", spec.mDelay);
    if (!finite) {
      why = "'seconds' and 'delay' must be finite";
      return false;
    }
    spec.mSeconds = std::max(spec.mSeconds, 0.0f);
    spec.mDelay = std::max(spec.mDelay, 0.0f);

    lua_pushstring(L, "ease");
    lua_rawget(L, t);
    if (lua_isstring(L, -1)) {
      const char* const ease = lua_tostring(L, -1);
      static constexpr std::pair<const char*, UiEase> kEases[] = {
        {"linear", UiEase::Linear},
        {"in", UiEase::In},
        {"out", UiEase::Out},
        {"inout", UiEase::InOut},
        {"back", UiEase::Back}
      };
      bool known = false;
      for (const auto& [name, value] : kEases) {
        if (std::strcmp(name, ease) == 0) {
          spec.mEase = value;
          known = true;
        }
      }
      if (!known) {
        why = std::string("unknown ease '") + ease + "'";
        lua_pop(L, 1);
        return false;
      }
    }
    lua_pop(L, 1);

    lua_pushstring(L, "notify");
    lua_rawget(L, t);
    spec.mNotify = lua_toboolean(L, -1) != 0;
    lua_pop(L, 1);
    return true;
  }
} // namespace moho
