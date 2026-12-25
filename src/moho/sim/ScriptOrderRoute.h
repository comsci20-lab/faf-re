// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <string_view>

namespace moho
{
  /**
   * Added in our engine implementation: the attack-move of FAF's orders panel. FAF gives a script order that does
   * nothing and has the sim's Lua put the real one in its place (SimCallbacks.lua AttackMove). Where that can't work,
   * no script order goes out:
   * - It leaves structures out, as it has no order for a rally point. Where every unit is a factory with a rally point,
   *   `issueRallyPoint` gets them.
   * - It looks for the script order at the end of the queue, where it isn't while it waits on this client
   *   (`UserUnit::HoldOrder`). Where it would wait for a unit that `holdsOrders`, `issueAttackMove` gets them all.
   * Any other selection gets the script order for all its units, as FAF's panel gives it.
   */
  template <
    typename TUnits,
    typename TIsRallyFactory,
    typename THoldsOrders,
    typename TIssueRallyPoint,
    typename TIssueAttackMove,
    typename TIssueScript>
  void RouteScriptOrder(
    const std::string_view taskName,
    const TUnits& units,
    TIsRallyFactory&& isRallyFactory,
    THoldsOrders&& holdsOrders,
    TIssueRallyPoint&& issueRallyPoint,
    TIssueAttackMove&& issueAttackMove,
    TIssueScript&& issueScript
  )
  {
    if (taskName == "AttackMove" && !units.empty() && std::ranges::all_of(units, isRallyFactory)) {
      issueRallyPoint(units);
    } else if (taskName == "AttackMove" && std::ranges::any_of(units, holdsOrders)) {
      issueAttackMove(units);
    } else {
      issueScript(units);
    }
  }
} // namespace moho
