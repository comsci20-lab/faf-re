// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/debug/RDebugOverlayTypeInfo.h"

#include "moho/debug/RDebugOverlay.h"
#include "moho/debug/RDebugOverlayReflectionHelpers.h"

namespace moho
{
  RDebugOverlayTypeInfo::~RDebugOverlayTypeInfo() = default;

  const char* RDebugOverlayTypeInfo::GetName() const
  {
    return "RDebugOverlay";
  }

  void RDebugOverlayTypeInfo::Init()
  {
    size_ = sizeof(RDebugOverlay);
    AddBase_RObject(this);
    scfa::RType::Init();
    Finish();
  }

  void RDebugOverlayTypeInfo::AddBase_RObject(
    scfa::RType* const typeInfo
  )
  {
    debug_reflection::AddBaseRObject(typeInfo);
  }
} // namespace moho
