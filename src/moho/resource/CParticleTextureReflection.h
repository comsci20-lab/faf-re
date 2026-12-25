// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CParticleTexture;
}

namespace scfa
{
  /**
   * Builds one typed reflection reference for a `CParticleTexture*` lane,
   * resolving derived runtime type + base adjustment when needed.
   */
  scfa::RRef* RRef_CParticleTexture(scfa::RRef* outRef, moho::CParticleTexture* value);

} // namespace scfa
