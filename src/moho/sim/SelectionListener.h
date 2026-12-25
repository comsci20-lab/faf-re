// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "scfa/core/utils/NonCopyable.h"
#include "ISessionListener.h"
#include "SSelectionEvent.h"
#include "moho/misc/Listener.h"

namespace moho
{
  /**
   * SelectionListener
   *
   * The session attach hook subscribes this listener to the session's
   * selection broadcaster.
   */
  class SelectionListener : public ISessionListener, public Listener<SSelectionEvent>
  {
  public:
    /**
     * Re-links this listener node into the provided session-listener lane.
     */
    void AttachToSessionListenerLane(CWldSession* session) override;

    /**
     * Unlinks this listener node from its current session-listener lane.
     */
    void DetachFromSessionListenerLane(CWldSession* session) override;

    /**
     * Builds four Lua sequence tables from the previous/current/added/removed selection sets carried by `event`, then
     * dispatches them to `/lua/ui/game/gamemain.lua:OnSelectionChanged(prev, current, added, removed)`.
     */
    void OnEvent(SSelectionEvent event) override;
  };
} // namespace moho
