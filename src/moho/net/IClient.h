// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstdint>

#include "CMessageStream.h"
#include "scfa/core/streams/MemBufferStream.h"
#include "legacy/containers/Vector.h"

namespace moho
{
  struct BVIntSet;
  class CClientBase;

  class IClient
  {
  public:
    virtual BVIntSet* GetValidCommandSources() = 0;

    /**
     * Returns true when no ejection is pending for this client.
     */
    virtual bool NoEjectionPending() = 0;

    /**
     * Returns an auxiliary status metric. Exact semantics are still unresolved.
     * Local clients return 0 in FA; net clients query their transport peer.
     */
    virtual float GetStatusMetricA() = 0;

    /**
     * Returns a second auxiliary status metric. Exact semantics are unresolved.
     * Local clients return 0 in FA; net clients return -1 when no peer exists.
     */
    virtual float GetStatusMetricB() = 0;

    virtual const fa::vector<int32_t>* GetLatestAcksVector() = 0;

    virtual void GetLatestBeatDispatchedRemote(uint32_t& out) = 0;

    virtual void GetAvailableBeatRemote(uint32_t& out) = 0;

    virtual void Process(CMessage& msg) = 0;

    virtual void ReceiveChat(scfa::MemBuffer<const char> data) = 0;

    virtual void GetQueuedBeat(uint32_t& out) = 0;

    virtual void Eject() = 0;

    /**
     * Collects the clients that have authored a pending eject request against
     * this client (the "ejectedBy" set surfaced to Lua).
     */
    virtual void CollectEjecters(fa::vector<const CClientBase*>& out) = 0;

    virtual int GetSimRate() = 0;

    IClient(const char* name, int index, int32_t ownerId);

    /**
     * Returns the client index lane stored in this record.
     */
    [[nodiscard]]
    int GetIndex() const;

    /**
     * Returns the owner-id lane stored in this record.
     */
    [[nodiscard]]
    int32_t GetOwnerId() const;

    /**
     * Exposes the client nickname string tracked by this client record.
     */
    [[nodiscard]]
    const fa::string& GetNickname() const
    {
      return mNickname;
    }

  protected:
    fa::string mNickname;
    int mIndex{0};
    int32_t mOwnerId{0};
  };
} // namespace moho
