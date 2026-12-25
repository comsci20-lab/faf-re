// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "CClientBase.h"

namespace moho
{
  class CClientManagerImpl;

  class CLocalClient : public CClientBase
  {
  public:
    /**
     * Runs the local-client derived constructor lane by forwarding to
     * `CClientBase` initialization and binding the `CLocalClient` vtable.
     */
    CLocalClient(
      int32_t index,
      CClientManagerImpl* manager,
      const char* name,
      int32_t ownerId,
      BVIntSet& commandSources,
      uint32_t sourceId
    );

    /**
     * `CLocalClient` adds no data members of its own, so the vtable-slot-2 scalar deleting destructor just tail-calls
     * `CClientBase::~CClientBase` then conditionally frees the object.
     */
    ~CLocalClient() override = default;

    /**
     * float ()
     *
     * Returns constant `0.0f` for local clients.
     */
    float GetStatusMetricA() override;

    /**
     * float ()
     *
     * Returns constant `0.0f` for local clients.
     */
    float GetStatusMetricB() override;

    /**
     * Takes manager lock, runs shared base incoming-message processing, and
     * signals current manager event when marshaller has no bound manager.
     */
    void Process(CMessage& msg) override;

    /**
     * void ()
     *
     * Logs local client banner then forwards to `CClientBase::Debug()`.
     */
    void Debug() override;
  };
} // namespace moho
