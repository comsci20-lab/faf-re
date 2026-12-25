// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/entity/EntityCategoryReflection.h"

namespace moho
{
  /**
   * Added in our engine implementation (sim_CategoryLookupCache): every `EntityCategoryLookupTable` built moves this
   * on, so a name cached against an earlier table, even one at the same address, misses.
   */
  void NoteEntityCategoryTableBuilt() noexcept;

  extern bool sim_CategoryLookupCache;

  struct SFootprint;
  struct SNamedFootprint;
  struct SRuleFootprintsBlueprint;

  // `RRuleGameRulesImpl::GetEntityCategory` (RRuleGameRules vtable slot 22) is
  // defined in EntityCategoryLookupResolver.cpp next to its lookup cache. This
  // header used to declare a separate `EntityCategoryLookupResolver` interface
  // that callers reached by casting `RRuleGameRulesImpl*`.

  /**
   * Parses a comma-separated category expression against a game-rules category lookup table. Each comma clause
   * intersects its space-separated terms; every non-empty clause is then unioned into `out`.
   */
  EntityCategorySet*
  ParseEntityCategory(const void* categoryLookup, EntityCategorySet* out, const char* categoryExpression);
} // namespace moho
