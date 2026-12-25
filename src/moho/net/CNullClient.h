// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "CClientBase.h"

namespace moho
{
  class CClientManagerImpl;

  class CNullClient : public CClientBase
  {
  public:
    /**
     * Runs the null-client derived constructor lane by forwarding to
     * `CClientBase` initialization and binding the `CNullClient` vtable.
     */
    CNullClient(
      int32_t index,
      CClientManagerImpl* manager,
      const char* name,
      int32_t ownerId,
      BVIntSet& commandSources,
      uint32_t sourceId
    );

    /**
     * Scalar-deleting virtual teardown entry for null clients.
     */
    ~CNullClient() override;

    /**
     * Returns constant `0.0f` for null clients.
     */
    float GetStatusMetricA() override;

    /**
     * Returns constant `0.0f` for null clients.
     */
    float GetStatusMetricB() override;

    /**
     * Intentionally ignores outgoing message payloads.
     */
    void Process(CMessage& msg) override;

    /**
     * Logs null-client banner then delegates to `CClientBase::Debug()`.
     */
    void Debug() override;
  };
} // namespace moho
