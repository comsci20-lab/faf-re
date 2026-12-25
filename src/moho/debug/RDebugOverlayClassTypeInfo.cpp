// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/debug/RDebugOverlayClassTypeInfo.h"

#include "moho/debug/RDebugOverlayClass.h"
#include "moho/debug/RDebugOverlayReflectionHelpers.h"

namespace moho
{
  RDebugOverlayClassTypeInfo::~RDebugOverlayClassTypeInfo() = default;

  const char* RDebugOverlayClassTypeInfo::GetName() const
  {
    return "RDebugOverlayClass";
  }

  void RDebugOverlayClassTypeInfo::Init()
  {
    size_ = sizeof(RDebugOverlayClass);
    AddBase_RType(this);
    scfa::RType::Init();
    Finish();
  }

  void RDebugOverlayClassTypeInfo::AddBase_RType(
    scfa::RType* const typeInfo
  )
  {
    debug_reflection::AddBaseRType(typeInfo);
  }
} // namespace moho
