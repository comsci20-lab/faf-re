// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/net/INetNATTraversalProvider.h"

#include <typeinfo>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  scfa::RType* INetNATTraversalProvider::sType = nullptr;

  scfa::RType* INetNATTraversalProvider::StaticGetClass()
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(INetNATTraversalProvider));
    }
    return sType;
  }
} // namespace moho
