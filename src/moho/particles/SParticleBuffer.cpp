// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/particles/SParticleBuffer.h"

namespace moho
{
  /**
   * Initializes the three submit lanes to empty legacy-vector state.
   */
  SParticleBuffer::SParticleBuffer()
    : mParticles()
    , mTrails()
    , mBeams()
    , mLights()
    , mEnvironment()
  {}
} // namespace moho
