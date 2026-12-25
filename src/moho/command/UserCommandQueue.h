// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/containers/FastVector.h"
#include "legacy/containers/Deque.h"
#include "moho/command/CmdDefs.h"
#include "moho/misc/WeakPtr.h"

namespace moho
{
  class UserUnit;
  struct UserCommandIssueHelper;

  /**
   * What one pending queue edit does when the queue replays it over the
   * acknowledged links (`RebuildAndGetUserUnitManagerQueue`): the switch on the entry's edit kind.
   */
  enum class EUserQueueEdit : std::int32_t
  {
    Add = 0,    // UserUnitManagerAdd
    Reset = 1,  // ResetUserUnitManagerState
    Remove = 2, // RecordUnitManagerCommandHelperRemoval
  };

  /**
   * One edit the UI made to a unit's command queue ahead of the sim. Until the
   * sim's sequence reaches `mCommandId` (`AdvanceUserCommandManagerBySeq`) the
   * edit is replayed over the acknowledged links, which is what puts a command
   * in the queue the moment it is issued.
   */
  struct UserManagerHelperEntry
  {
    UserManagerHelperEntry(
      const CmdId commandId,
      const EUserQueueEdit edit,
      UserCommandIssueHelper* const helper,
      const CmdId index
    ) noexcept
      : mCommandId(commandId)
      , mEdit(edit)
      , mHelper(helper)
      , mIndex(index)
    {}

    CmdId mCommandId; // the command this edit belongs to
    EUserQueueEdit mEdit;
    UserCommandIssueHelper* mHelper; // the command added or removed; null for Reset
    CmdId mIndex;                    // Add: the issue data's `mIndex`; a 0xFF source byte appends mHelper
  };

  /**
   * The per-unit command queue hanging off `UserUnit::mManager` and
   * `UserUnit::mFactoryManager` (0x3C8 / 0x3CC).
   *
   * There is no vtable: the first word is the owning unit, not a vptr.
   *
   * Each link is a weak reference to the command's issue helper, so a command
   * the session retires leaves a null link behind rather than a dangling
   * pointer. `primaryLinks` holds what the sim acknowledged; while edits are
   * pending, `resolvedLinks` is that run with the edits replayed over it.
   *
   * The destructor is the implicit one: `resolvedLinks`, the edit ring, then
   * `primaryLinks`, each run's links unlinked and its heap block freed.
   */
  class UserCommandQueue
  {
  public:
    /**
     * Stores the owner and lets the members arm themselves: both link runs on their inline pairs, the edit ring empty,
     * the resolved run clean.
     */
    explicit UserCommandQueue(UserUnit* owner);

    UserUnit* ownerUnit;
    scfa::fastvector_n<WeakPtr<UserCommandIssueHelper>, 2> primaryLinks;
    fa::deque<UserManagerHelperEntry> issueQueue;
    scfa::fastvector_n<WeakPtr<UserCommandIssueHelper>, 2> resolvedLinks;
    std::uint8_t resolvedLinksDirty;
  };
} // namespace moho
