// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho::audio_reflection
{
  [[nodiscard]] scfa::RType* ResolveISoundManagerType();
  [[nodiscard]] scfa::RType* ResolveCScriptEventType();

  void AddBase(scfa::RType* ownerType, scfa::RType* baseType);

} // namespace moho::audio_reflection
