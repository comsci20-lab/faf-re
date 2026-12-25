// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include "scfa/core/reflection/Reflection.h"
#include <cstdint>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/utils/Global.h"
#include "moho/particles/SWorldParticle.h"

namespace
{

  /**
   * Default-constructs the `scfa::SerHelperBase` base and binds the
   * load/save callback fields (vtable slot 0 `Init()` dispatched later by
   * `scfa::SerHelperBase::InitNewHelpers`). The previous raw-struct stand-in
   * for this helper required an explicit
   * `register_SWorldParticleBlendModePrimitiveSerializer()` call from a
   * bootstrap struct to run its equivalent logic; the real binary never
   * does that -- the global's own dynamic initializer is the entire
   * registration.
   *
   * Doxygen block on `scfa::PrimitiveSerHelper` in Reflection.h.
   *
   * No dead low-address duplicate found for this one.
   */
  scfa::PrimitiveSerHelper<moho::SWorldParticle::BlendMode, int> gSWorldParticleBlendModePrimitiveSerializer;

  /**
   * Default-constructs the `scfa::SerHelperBase` base and binds the load/save
   * callback fields (vtable slot 0 `Init()` dispatched later by
   * `scfa::SerHelperBase::InitNewHelpers`).
   *
   * Doxygen block on `scfa::PrimitiveSerHelper` in Reflection.h.
   *
   * No dead low-address duplicate found for this one.
   */
  scfa::PrimitiveSerHelper<moho::SWorldParticle::ZMode, int> gSWorldParticleZModePrimitiveSerializer;

} // namespace

namespace moho
{
} // namespace moho
