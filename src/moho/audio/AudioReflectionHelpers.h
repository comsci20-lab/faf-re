// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include "gpg/core/reflection/Reflection.h"

namespace moho::audio_reflection
{
  [[nodiscard]] gpg::RType* ResolveISoundManagerType();
  [[nodiscard]] gpg::RType* ResolveCScriptEventType();

  void AddBase(gpg::RType* ownerType, gpg::RType* baseType);

} // namespace moho::audio_reflection
