// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/misc/ScrActivation.h"

#include <new>

namespace
{
} // namespace

/**
 * Copy-constructs one script activation entry from another activation lane.
 */
moho::ScrActivation::ScrActivation(
  const ScrActivation& other
)
  : file()
  , name()
  , line(0)
{
  file.assign(other.file, 0U, fa::string::npos);
  name.assign(other.name, 0U, fa::string::npos);
  line = other.line;
}

/**
 * fa::string const &,fa::string const &,int Initializes one script activation entry from file/name string lanes and
 * stores the associated source line.
 */
moho::ScrActivation::ScrActivation(
  const fa::string& filePath,
  const fa::string& activationName,
  const int lineNumber
)
  : file()
  , name()
  , line(0)
{
  file.assign(filePath, 0U, fa::string::npos);
  name.assign(activationName, 0U, fa::string::npos);
  line = lineNumber;
}

/**
 * Resets script activation string lanes and releases heap-backed storage.
 */
moho::ScrActivation::~ScrActivation()
{
  name.tidy(true, 0U);
  file.tidy(true, 0U);
}
