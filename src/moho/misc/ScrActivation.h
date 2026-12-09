// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include <cstddef>

#include "legacy/containers/String.h"

namespace moho
{
  class ScrActivation
  {
  public:
    /**
     * Address: 0x004B8FB0 (FUN_004B8FB0, Moho::ScrActivation::ScrActivation)
     *
     * Moho::ScrActivation const &
     *
     * What it does:
     * Copy-constructs one script activation entry from another activation lane.
     */
    ScrActivation(const ScrActivation& other);

    /**
     * Address: 0x004AFF80 (FUN_004AFF80, Moho::ScrActivation::ScrActivation)
     *
     * fa::string const &,fa::string const &,int
     *
     * What it does:
     * Initializes one script activation entry from file/name string lanes and
     * stores the associated source line.
     */
    ScrActivation(const fa::string& filePath, const fa::string& activationName, int lineNumber);

    /**
     * Address: 0x004B0000 (FUN_004B0000, Moho::ScrActivation::~ScrActivation)
     *
     * What it does:
     * Resets script activation string lanes and releases heap-backed storage.
     */
    virtual ~ScrActivation();

  public:
    fa::string file; // +0x04
    fa::string name; // +0x20
    int line;        // +0x3C
  };

  SCFA_LAYOUT_ASSERT(offsetof(ScrActivation, file) == 0x04, "ScrActivation::file offset must be 0x04");
  SCFA_LAYOUT_ASSERT(offsetof(ScrActivation, name) == 0x20, "ScrActivation::name offset must be 0x20");
  SCFA_LAYOUT_ASSERT(offsetof(ScrActivation, line) == 0x3C, "ScrActivation::line offset must be 0x3C");
  SCFA_LAYOUT_ASSERT(sizeof(ScrActivation) == 0x40, "ScrActivation size must be 0x40");
} // namespace moho
