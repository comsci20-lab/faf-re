// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine definitions the standalone difffuzz build does not compile (plan
// WPR.21). moho/collision/CColPrimitiveBase.cpp is compiled whole for the
// collision rows; its box SetTransform (VAxes3), CColPrimitiveBase::Collide
// (the assert) and Vector4f.cpp's ToString (STR_Printf) reach TUs that pull in
// reflection, the renderer's math and scfa's strings. No target calls those
// paths: reaching one aborts. scfa_math_dump links the engine and does not use
// this file.

#include "scfa/core/containers/String.h"
#include "scfa/core/utils/Global.h"
#include "moho/math/MathReflection.h"

#include <cstdio>
#include <cstdlib>

namespace
{
  [[noreturn]] void NoEngineDefinition(
    const char* const name
  )
  {
    std::fprintf(stderr, "difffuzz: %s called, but this build does not compile its engine TU\n", name);
    std::abort();
  }
} // namespace

namespace scfa
{
  void HandleAssertFailure(
    const char*,
    int,
    const char*
  )
  {
    NoEngineDefinition("scfa::HandleAssertFailure");
  }
  fa::string STR_Printf(
    const char*,
    ...
  )
  {
    NoEngineDefinition("scfa::STR_Printf");
  }
} // namespace scfa

namespace moho
{
  VAxes3::VAxes3(
    const moho::math::Quaternionf&
  )
  {
    NoEngineDefinition("moho::VAxes3::VAxes3(quat) (MathReflection.cpp)");
  }
} // namespace moho
