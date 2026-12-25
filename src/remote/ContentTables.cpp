// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "remote/ContentTables.h"

#include <string>
#include <vector>

#include "moho/sim/RRuleGameRules.h"

// Added in our engine implementation, server mode: see ContentTables.h. Reads the rules'
// blueprint maps only.

namespace scfa::remote
{
  namespace
  {
    void AppendKeys(
      const moho::RRuleGameRulesBlueprintMap& map,
      std::vector<std::string>& names
    )
    {
      for (const auto& [id, blueprint] : map) {
        if (blueprint != nullptr) {
          names.emplace_back(id.c_str());
        }
      }
    }
  } // namespace

  wire::SContentTables BuildContentTables(
    moho::RRuleGameRules& rules
  )
  {
    std::vector<std::string> blueprints;
    AppendKeys(rules.GetUnitBlueprints(), blueprints);
    AppendKeys(rules.GetPropBlueprints(), blueprints);
    AppendKeys(rules.GetProjectileBlueprints(), blueprints);

    std::vector<std::string> meshes;
    AppendKeys(rules.GetMeshBlueprints(), meshes);

    wire::SContentTables tables;
    tables.blueprints = wire::COrdinalTable::Build(blueprints);
    tables.meshes = wire::COrdinalTable::Build(meshes);
    tables.sounds = wire::COrdinalTable::Build({});
    return tables;
  }
} // namespace scfa::remote
