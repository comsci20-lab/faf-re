// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/utils/NonCopyable.h"

namespace scfa::gal
{
  /**
   * The backend's fixed-function and default render state. The interface
   * is only its destructor; `Device::GetPipelineState` (slot 8) hands out
   * the device's instance, and each backend keeps its own state objects
   * behind it.
   */
  class PipelineState : private scfa::NonCopyable
  {
  public:
    /**
     * Installs the abstract pipeline-state vtable.
     */
    PipelineState();

    /**
     * Reinstalls the abstract pipeline-state vtable.
     */
    virtual ~PipelineState() = 0;
  };
} // namespace scfa::gal
