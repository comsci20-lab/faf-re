// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "legacy/containers/Map.h"

namespace scfa::gal
{
  /**
   * The value `StateManagerD3D9` last handed the device for each state of
   * one kind, so a D3DX effect setting the same state twice costs one device
   * call. One cache holds the render states; there is one per sampler and one
   * per texture stage.
   */
  template <class StateT, class ValueT>
  class StateCache
  {
  public:
    using state_type = StateT;
    using value_type = ValueT;

    /**
     * An empty cache. `StateManagerD3D9`'s constructor inlines the render-state one and hands the other two to
     * `eh vector constructor iterator` for its sampler and stage arrays.
     */
    StateCache() = default;

    /**
     * Frees the map. The array element copies are the ones `StateManagerD3D9`'s constructor passes to
     * `eh vector constructor iterator` and its destructor to `eh vector destructor iterator`.
     */
    virtual ~StateCache() = default;

    /**
     * Records `value` for `state`. False only when the cache already holds
     * exactly that value, i.e. when the device call can be skipped.
     */
    bool Update(
      const state_type& state,
      const value_type& value
    )
    {
      const typename fa::map<state_type, value_type>::iterator it = tree_.find(state);
      if (it == tree_.end()) {
        tree_[state] = value;
        return true;
      }

      if (value == it->second) {
        return false;
      }

      it->second = value;
      return true;
    }

  protected:
    fa::map<state_type, value_type> tree_;
  };
} // namespace scfa::gal
