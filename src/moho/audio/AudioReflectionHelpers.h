// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho::audio_reflection
{
  [[nodiscard]] scfa::RType* ResolveISoundManagerType();
  [[nodiscard]] scfa::RType* ResolveCScriptEventType();

  void AddBase(scfa::RType* ownerType, scfa::RType* baseType);

} // namespace moho::audio_reflection
