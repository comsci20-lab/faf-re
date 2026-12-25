// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/String.h"
#include "moho/containers/TDatList.h"

namespace moho
{
  class RDebugOverlayClass : public scfa::RType
  {
  public:
    /**
     * Initializes one debug-overlay type descriptor with self-linked intrusive
     * list node lanes and empty token/description strings.
     */
    RDebugOverlayClass();

    /**
     * Returns cached reflection descriptor for `RDebugOverlayClass`.
     */
    [[nodiscard]]
    scfa::RType* GetClass() const override;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef() override;

    ~RDebugOverlayClass() override;

    /**
     * Stores overlay description/token labels and links this descriptor into
     * the process-global debug-overlay-class registry list.
     */
    void RegisterOverlayClass(const char* overlayDescription, const char* overlayToken);

  public:
    TDatListItem<RDebugOverlayClass, void> mOverlayClassLink;
    fa::string mOverlayToken;
    fa::string mOverlayDescription;
  };

  /**
   * Returns the registry of debug-overlay classes: a function-local static list, constructed on first use with its
   * destructor registered with `atexit`.
   */
  [[nodiscard]]
  TDatList<RDebugOverlayClass, void>& GetDbgOverlays();
} // namespace moho
