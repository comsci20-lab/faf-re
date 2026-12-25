// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "legacy/containers/String.h"

namespace moho
{
  class ScrActivation
  {
  public:
    /**
     * Copy-constructs one script activation entry from another activation lane.
     */
    ScrActivation(const ScrActivation& other);

    /**
     * fa::string const &,fa::string const &,int Initializes one script activation entry from file/name string lanes and
     * stores the associated source line.
     */
    ScrActivation(const fa::string& filePath, const fa::string& activationName, int lineNumber);

    /**
     * Resets script activation string lanes and releases heap-backed storage.
     */
    virtual ~ScrActivation();

  public:
    fa::string file;
    fa::string name;
    int line;
  };
} // namespace moho
