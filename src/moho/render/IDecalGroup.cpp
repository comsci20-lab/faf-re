// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include "moho/render/IDecalGroup.h"

namespace moho
{
  /**
   * Address: 0x00877240 (FUN_00877240, ??0IDecalGroup@Moho@@QAE@XZ)
   * Address: 0x00877230 (FUN_00877230) - the vtable store the constructor
   *   inlines.
   *
   * What it does:
   * Initializes one decal-group base object with the `IDecalGroup` vtable.
   */
  IDecalGroup::IDecalGroup() = default;
} // namespace moho
