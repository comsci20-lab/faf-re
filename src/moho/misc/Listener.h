// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/containers/DList.h"

namespace moho
{
  enum EFormationdStatus : std::int32_t;

  /**
   * One subscriber to a `Broadcaster<TEvent>`.
   *
   * RTTI (every instantiation): a one-slot vtable and a
   * `scfa::DListItem<Listener<TEvent>>` base, which carries the
   * `boost::noncopyable` at the same offset. The node is what links the
   * listener onto its broadcaster's ring, so a listener is found from a ring
   * node with `DListItem::Get()`.
   */
  template <class TEvent>
  class Listener : public scfa::DListItem<Listener<TEvent>>
  {
  public:
    /**
     * Self-links the listener's node (the `DListItem` base) and installs the
     * instantiation's vtable.
     */
    Listener() = default;

    /**
     * Nothing of its own; the `DListItem` base's destructor unlinks the listener from whatever broadcaster it is on.
     * Not virtual: the vtable has one slot.
     */
    ~Listener() = default;

    virtual void OnEvent(TEvent event) = 0;
  };

  using Listener_EFormationdStatus = Listener<EFormationdStatus>;
} // namespace moho
