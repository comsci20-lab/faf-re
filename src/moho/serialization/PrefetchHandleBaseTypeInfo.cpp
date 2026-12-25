// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/serialization/PrefetchHandleBaseTypeInfo.h"

#include <typeinfo>

#include "moho/serialization/PrefetchHandleBase.h"

namespace moho
{
  PrefetchHandleBaseTypeInfo::PrefetchHandleBaseTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(PrefetchHandleBase), this);
  }

  PrefetchHandleBaseTypeInfo::~PrefetchHandleBaseTypeInfo() = default;

  const char* PrefetchHandleBaseTypeInfo::GetName() const
  {
    return "PrefetchHandleBase";
  }

  void PrefetchHandleBaseTypeInfo::Init()
  {
    size_ = sizeof(PrefetchHandleBase);
    scfa::RType::Init();
    Finish();
  }
} // namespace moho
