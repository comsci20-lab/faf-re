// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ui/UiRuntimeTypes.h"

#include <typeinfo>

#include "scfa/core/reflection/Reflection.h"

namespace
{
  template <typename T>
  [[nodiscard]] scfa::RType* CachedUpcastTypeFromTypeInfo()
  {
    static scfa::RType* cached = nullptr;
    if (cached == nullptr) {
      cached = scfa::LookupRType(typeid(T));
    }
    return cached;
  }

} // namespace
