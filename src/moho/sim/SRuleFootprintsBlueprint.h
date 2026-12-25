// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "legacy/containers/Vector.h"
#include "moho/path/SNamedFootprint.h"

namespace scfa
{
  class RType;
} // namespace scfa

namespace moho
{
  /**
   * The rules' footprint table: every `SNamedFootprint` `/lua/footprints.lua`
   * specs through `SpecFootprints`, in spec order, so a footprint's `mIndex`
   * is its position in the list.
   *
   * `SRuleFootprintsBlueprintTypeInfo::Init` reflects it as one field,
   * `Footprints`, of type `list<SNamedFootprint>` at offset 0.
   */
  struct SRuleFootprintsBlueprint
  {
    static scfa::RType* sType;

    fa::list<SNamedFootprint> mFootprints;
  };

  /**
   * Constructs and preregisters startup RTTI storage for `SRuleFootprintsBlueprint`.
   */
  [[nodiscard]] scfa::RType* preregister_SRuleFootprintsBlueprintTypeInfo();

  /**
   * Preregisters `SRuleFootprintsBlueprint` RTTI.
   */
  void register_SRuleFootprintsBlueprintTypeInfoStartup();
} // namespace moho
