// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/misc/WeakPtr.h"
#include "moho/task/CCommandTask.h"

namespace scfa
{
  class ReadArchive;
  class RType;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class Unit;

  /**
   * Task lane used when command-dispatch issues pod assist behavior.
   */
  class CUnitPodAssist : public CCommandTask
  {
  public:
    /**
     * `CUnitPodAssistTypeInfo::NewRef` and its `CtrRef` sibling: only the dispatch lane and the assist link are
     * written. Default-constructs one task for the reflection factory.
     */
    CUnitPodAssist();
    static scfa::RType* sType;

    /**
     * Initializes pod-assist task state, marks the owning unit with `UNITSTATE_AssistingCommander`, binds creator
     * weak-target lane, and transitions task state to waiting.
     */
    explicit CUnitPodAssist(CCommandTask* dispatchTask);

    /**
     * Allocates one pod-assist task and runs the dispatch-bound constructor.
     */
    [[nodiscard]] static CUnitPodAssist* Create(CCommandTask* dispatchTask);

    /**
     * Executes pod-assist teardown by calling `Kill`, clearing the assisting unit-state bit, unlinking assist-target
     * weak-chain ownership, and delegating final cleanup to `CCommandTask`.
     */
    ~CUnitPodAssist() override;

    /**
     * Looks for assist work first; when there is none, runs the docking sequence that returns the pod to its host —
     * claim a pickup slot, fly to the attach bone while leading the host's motion, attach, then idle.
     */
    int Execute() override;

    /**
     * Terminates active pod-assist transport linkage, detaches/removes pickup reservations as needed, stops owner unit
     * motion, and returns the task to preparing state.
     */
    void Kill();

    /**
     * Returns true when owner command queue has at least two entries and the
     * next queued command weak slot resolves to a live command object.
     */
    [[nodiscard]] bool HasNextCommand() const;

    /**
     * For station-assist pod auto mode, scans nearby allied units in guard radius, chooses the nearest eligible assist
     * target, then dispatches repair or reclaim follow-up work.
     */
    [[nodiscard]] bool TryIssueNearbyAssistTask();

    /**
     * For non-station pod assist lanes, evaluates current assist-target/focus
     * state and dispatches repair or reclaim follow-up work when possible.
     */
    [[nodiscard]] bool TryIssueFocusedAssistTask();

    /**
     * Reads the CCommandTask base via the cached `CCommandTask` RType, then reads the dispatch-task pointer
     * (`mDispatchTask`) and the assist-target `WeakPtr<Unit>` from the archive.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Writes the CCommandTask base, then writes the dispatch-task as an
     * UNOWNED raw pointer ref, then writes the assist-target weak ref.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

  public:
    WeakPtr<Unit> mAssistTarget;
    CCommandTask* mDispatchTask;
  };
} // namespace moho

namespace scfa
{
} // namespace scfa
