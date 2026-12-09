// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include "moho/net/INetNATTraversalProvider.h"

#include <typeinfo>

#include "gpg/core/reflection/Reflection.h"

namespace moho
{
  gpg::RType* INetNATTraversalProvider::sType = nullptr;

  gpg::RType* INetNATTraversalProvider::StaticGetClass()
  {
    if (!sType) {
      sType = gpg::LookupRType(typeid(INetNATTraversalProvider));
    }
    return sType;
  }
} // namespace moho
