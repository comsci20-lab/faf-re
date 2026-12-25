// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/PauseListener.h"

#include <cstddef>
#include <cstdint>

#include "scfa/core/utils/Logging.h"
#include "legacy/exceptions/StdExcept.h"
#include "lua/LuaObject.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/sim/CWldSession.h"
#include "moho/unit/Broadcaster.h"

namespace moho
{
  /**
   * Subscribes this listener to the session's pause broadcaster.
   */
  void PauseListener::AttachToSessionListenerLane(
    CWldSession* const session
  )
  {
    session->mPauseBroadcaster.AddListener(this);
  }

  /**
   * Detaches this pause-listener node from its current lane and leaves it
   * self-linked.
   */
  void PauseListener::DetachFromSessionListenerLane(
    CWldSession* const
  )
  {
    ListUnlink();
  }

  /**
   * Imports `/lua/ui/game/gamemain.lua` from the active world session's Lua state, resolves its `OnUserPause` function,
   * and calls it with the pause flag carried by `event`.
   */
  void PauseListener::OnEvent(
    const SPauseEvent event
  )
  {
    // The whole body is guarded (runtime_error, try states 0..5).
    try {
      LuaPlus::LuaState* const luaState = WLD_GetSession()->mState;

      LuaPlus::LuaFunction onUserPauseFn(SCR_Import(luaState, "/lua/ui/game/gamemain.lua")["OnUserPause"]);
      onUserPauseFn.Call_Bool(event.mPaused);
    } catch (const fa::runtime_error& error) {
      scfa::Warnf("Failure while running '/lua/ui/game/gamemain.lua:OnUserPause': %s", error.what());
    }
  }

  namespace
  {
    /**
     * The engine constructs exactly one PauseListener for the process lifetime, and its `OnEvent` slot is dispatched
     * from the session pause broadcaster whenever the pause state toggles.
     */
    [[nodiscard]] PauseListener& GlobalPauseListener() noexcept
    {
      static PauseListener sListener;
      return sListener;
    }

    /**
     * Constructs the process-global PauseListener and registers it with the
     * world-session loader's teardown callback vector during CRT `__xc_a`
     * static initialization, keeping the instance reachable from the startup
     * graph.
     *
     * The registry is typed on `ISessionListener`, this listener's primary
     * base, so the registration is an ordinary base conversion - the session
     * loader calls slot 0 (attach) on creation and slot 1 (detach) on teardown.
     */
    [[maybe_unused]] const bool kPauseListenerStaticInit = []() noexcept {
      PauseListener& listener = GlobalPauseListener();
      (void)WLD_AddOnTeardownCallback(static_cast<ISessionListener*>(&listener));
      return true;
    }();
  } // namespace
} // namespace moho
