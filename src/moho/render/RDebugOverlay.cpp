// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "RDebugOverlay.h"

#include <typeinfo>

#include "scfa/core/utils/Global.h"

namespace moho
{
  scfa::RType* RDebugOverlay::sType = nullptr;

  /**
   * Initializes the debug-overlay base lane and seeds intrusive links as a
   * singleton ring.
   */
  RDebugOverlay::RDebugOverlay() = default;

  RDebugOverlay::~RDebugOverlay() = default;

  void RDebugOverlay::Tick(
    Sim* /*sim*/
  )
  {}

  /**
   * Creates one reflected object through `typeInfo`, upcasts it to
   * `RDebugOverlay`, and returns the typed object pointer.
   */
  RDebugOverlay* RDebugOverlay::NewPtr(
    scfa::RType& typeInfo
  )
  {
    if (typeInfo.newRefFunc_ == nullptr) {
      return nullptr;
    }

    const scfa::RRef source = typeInfo.newRefFunc_();

    scfa::RType* overlayType = sType;
    if (overlayType == nullptr) {
      overlayType = scfa::LookupRType(typeid(RDebugOverlay));
      sType = overlayType;
    }

    const scfa::RRef upcast = scfa::REF_UpcastPtr(source, overlayType);
    if (upcast.mObj == nullptr) {
      scfa::HandleAssertFailure("invariant broken: result", 540, __FILE__);
      return nullptr;
    }

    return static_cast<RDebugOverlay*>(upcast.mObj);
  }
} // namespace moho
