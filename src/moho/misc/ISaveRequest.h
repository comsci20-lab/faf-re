// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "legacy/containers/String.h"

namespace scfa
{
  class WriteArchive;
}

namespace moho
{
  /**
   * Save request payload passed from `CSimDriver::Dispatch()` to request objects.
   */
  struct SSaveGameDispatchData
  {
    bool useSuggestedName = false;
    fa::string saveName;
  };

  /**
   * Defines the save-request archive/finalize contract consumed by sim driver.
   */
  class ISaveRequest
  {
  public:
    virtual scfa::WriteArchive* GetArchive() = 0;

    virtual void Save(const SSaveGameDispatchData& data) = 0;

  protected:
    /**
     * Initializes one save-request base interface object.
     */
    ISaveRequest();

    ~ISaveRequest() = default;
  };
} // namespace moho
