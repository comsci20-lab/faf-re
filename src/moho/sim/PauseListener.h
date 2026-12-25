// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstddef>

#include "scfa/core/utils/NonCopyable.h"
#include "ISessionListener.h"
#include "moho/misc/Listener.h"

namespace moho
{
  /**
   * Pause-state event payload delivered to `Listener<SPauseEvent>::OnEvent`.
   */
  struct SPauseEvent
  {
    bool mPaused;
  };

  /**
   * PauseListener
   *
   * The session attach hook subscribes this listener to the session's pause
   * broadcaster.
   */
  class PauseListener : public ISessionListener, public Listener<SPauseEvent>
  {
  public:
    /**
     * Subscribes this listener to `session->mPauseBroadcaster`.
     */
    void AttachToSessionListenerLane(CWldSession* session) override;

    /**
     * Unlinks this listener node from its current session-listener lane.
     */
    void DetachFromSessionListenerLane(CWldSession* session) override;

    /**
     * Imports `/lua/ui/game/gamemain.lua` from `sWldSession->mState`, resolves
     * its `OnUserPause` function, and invokes it with the pause flag.
     */
    void OnEvent(SPauseEvent event) override;
  };
} // namespace moho
