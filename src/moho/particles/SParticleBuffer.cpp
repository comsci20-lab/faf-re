// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include "moho/particles/SParticleBuffer.h"

namespace moho
{
  /**
   * Address: 0x00746890 (FUN_00746890, ??0SParticleBuffer@Moho@@QAE@XZ)
   *
   * What it does:
   * Initializes the three submit lanes to empty legacy-vector state.
   */
  SParticleBuffer::SParticleBuffer()
    : mParticles()
    , mTrails()
    , mBeams()
    , mLights()
  {}
} // namespace moho
