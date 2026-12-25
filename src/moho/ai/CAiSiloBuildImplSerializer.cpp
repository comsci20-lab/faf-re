// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/CAiSiloBuildImplSerializer.h"

#include <cstdint>
#include <cstdlib>
#include <typeinfo>

#include "moho/ai/CAiSiloBuildImpl.h"

using namespace moho;

namespace
{

} // namespace

/**
 * Historically forced construction of the (then lazily-constructed) `SSiloBuildInfoSerializer` singleton from an
 * explicit registration sequence.
 */
int moho::register_SSiloBuildInfoSerializer()
{
  return 0;
}

/**
 * Historically forced construction of the (then lazily-constructed) `CAiSiloBuildImplSerializer` singleton from an
 * explicit registration sequence.
 */
int moho::register_CAiSiloBuildImplSerializer()
{
  return 0;
}
