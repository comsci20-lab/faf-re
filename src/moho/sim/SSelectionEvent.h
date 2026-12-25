// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace moho
{
  class UserEntity;
  template <class T>
  class WeakSet;

  /**
   * SSelectionEvent
   *
   * The event is passed by value: each lane points at a `WeakSet<UserEntity>`
   * the listener reads but does not own.
   */
  struct SSelectionEvent
  {
    const WeakSet<UserEntity>* mPreviousSelection;
    const WeakSet<UserEntity>* mCurrentSelection;
    const WeakSet<UserEntity>* mAddedEntities;
    const WeakSet<UserEntity>* mRemovedEntities;
  };
} // namespace moho
