// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstdint>

#include "legacy/containers/String.h"
#include "moho/sim/SFootprint.h"

namespace moho
{
  /**
   * One entry of the rules' footprint table (`SRuleFootprintsBlueprint`): a
   * footprint shape plus the name blueprints refer to it by and its index in
   * the table, which is also the index of its `PathTables` cluster map.
   */
  struct SNamedFootprint : public SFootprint
  {
    /**
     * An all-zero footprint with no name and index -1: the element `RListType<SNamedFootprint>::SerLoad` reads into
     * (three zero floats, an empty string, `-1`) and the one `cfunc_SpecFootprintsL` fills from each spec.
     */
    SNamedFootprint()
      : SFootprint{}
    {}

    fa::string mName;
    std::int32_t mIndex = -1;
  };
} // namespace moho
