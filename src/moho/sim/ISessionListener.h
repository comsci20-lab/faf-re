// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

namespace moho
{
  class CWldSession;

  class ISessionListener
  {
  public:
    /**
     * Subscribes the listener to the new session's broadcaster; the session
     * loader passes the active session.
     */
    virtual void AttachToSessionListenerLane(CWldSession* session) = 0;

    /**
     * Unsubscribes the listener when the session is torn down.
     */
    virtual void DetachFromSessionListenerLane(CWldSession* session) = 0;
  };
} // namespace moho
