// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/containers/DList.h"

namespace moho
{
  class IConOutputHandler : public scfa::DListItem<IConOutputHandler, void>
  {
  public:
    /**
     * Receives one formatted console output line.
     */
    virtual void Handle(const char* text) = 0;

  protected:
    /**
     * Initializes the intrusive-list base node for one output handler object.
     */
    IConOutputHandler() noexcept;

    ~IConOutputHandler() = default;
  };

  using ConOutputHandlerList = scfa::DList<IConOutputHandler, void>;

  /**
   * Returns the process-wide intrusive list head for console output handlers.
   */
  ConOutputHandlerList& CON_GetOutputHandlers();
} // namespace moho
