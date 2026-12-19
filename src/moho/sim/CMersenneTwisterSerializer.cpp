// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.

#include <cstddef>
#include "scfa/core/reflection/Reflection.h"
#include <typeinfo>

#include "scfa/core/utils/Global.h"
#include "moho/sim/CMersenneTwister.h"
#include "moho/sim/CMersenneTwisterTypeInfo.h"

// Make CMersenneTwister registration run before default-segment bootstrap
// objects that query RTTI during static initialization.
namespace
{
  moho::CMersenneTwisterTypeInfo gCMersenneTwisterTypeInfo;

  /**
   * Materializes the global reflection descriptor for `CMersenneTwister`.
   */
  struct CMersenneTwisterTypeInfoRegistration
  {
    CMersenneTwisterTypeInfoRegistration()
    {
      (void)gCMersenneTwisterTypeInfo;
    }
  };

  CMersenneTwisterTypeInfoRegistration gCMersenneTwisterTypeInfoRegistration;
} // namespace

namespace moho
{
} // namespace moho

namespace
{
} // namespace
