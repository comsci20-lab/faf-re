// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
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
  {}
} // namespace moho
