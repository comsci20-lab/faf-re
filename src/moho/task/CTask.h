// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/utils/NonCopyable.h"
#include "moho/app/WinApp.h"
#include "moho/misc/InstanceCounter.h"
#include "platform/Platform.h"

namespace moho
{
  enum ETaskState
  {
    TASKSTATE_Preparing = 0x0,
    TASKSTATE_Waiting = 0x1,
    TASKSTATE_Starting = 0x2,
    TASKSTATE_Processing = 0x3,
    TASKSTATE_Complete = 0x4,
    TASKSTATE_5 = 0x5,
    TASKSTATE_6 = 0x6,
    TASKSTATE_7 = 0x7,
    TASKSTATE_8 = 0x8,
  };

  class CTaskThread;
  class CTaskStage;

  class MOHO_EMPTY_BASES CTask : public scfa::NonCopyable, public InstanceCounter<CTask>
  {
  public:
    /**
     * Saves this object's members. Inlined into
     * `scfa::SerSaveLoadHelper<CTask>::Serialize`.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Loads this object's members. Inlined into
     * `scfa::SerSaveLoadHelper<CTask>::Deserialize`.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    static scfa::RType* sType;
    [[nodiscard]] static scfa::RType* StaticGetClass();

    virtual ~CTask();

    virtual int Execute() = 0;

    CTask(CTaskThread* thread, bool owning);

    /**
     * Removes and optionally deletes all subtasks above `this` in the owning thread stack.
     */
    void TaskInterruptSubtasks();

    /**
     * Sets thread pending counter, unstages thread when needed, and optionally
     * interrupts subtasks recursively.
     */
    void TaskResume(bool recursiveInterrupt, int pendingFrames);

    /**
     * Allocates one `CTaskThread` on `stage` and pushes `dispatch` onto that thread's task stack, preserving the
     * previous top in `dispatch->mSubtask`.
     */
    static CTaskThread* CreateTaskThread(CTask* dispatch, CTaskStage* stage, bool own);

  public:
    CTaskThread* mOwnerThread{nullptr};
    bool mAutoDelete{false};
    bool* mDestroyFlag{nullptr};
    CTask* mSubtask{nullptr}; // task stack link
  };

  /**
   * Loads one `CTask` base lane through reflected type metadata.
   */
  void ReadCTaskBase(scfa::ReadArchive* archive, void* object, const scfa::RRef& ownerRef);

  /**
   * Saves one `CTask` base lane through reflected type metadata.
   */
  void WriteCTaskBase(scfa::WriteArchive* archive, const void* object, const scfa::RRef& ownerRef);

  class CTaskTypeInfo : public scfa::RType
  {
  public:
    ~CTaskTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  template <class T>
  class MOHO_EMPTY_BASES CPushTask : public CTask
  {
  public:
    /**
     * constructor path shared by `CPushTask<T>` instantiations.
     */
    CPushTask();

    /**
     * The before-wait stage's task body: the owner's push phase, then stay scheduled. A class with both a push and a
     * pull task gets one `Execute` per task.
     */
    int Execute() override
    {
      static_cast<T*>(this)->PushTask();
      return 1;
    }

  private:
  };
  // Sizes are asserted next to each owner (CMatchLobby.h, CLauncherLink.h):
  // `Execute` calls into the owner, so `CPushTask<void>` no longer compiles.

  template <class T>
  /**
   * Builds a `CTaskThread` on the before-wait stage and links this task as the
   * thread top, preserving existing subtask chaining.
   */
  CPushTask<T>::CPushTask()
    : CTask(new CTaskThread(&WIN_GetBeforeWaitStage()), false)
  {}

  template <class T>
  class MOHO_EMPTY_BASES CPullTask : public CTask
  {
  public:
    /**
     * constructor path shared by `CPullTask<T>` instantiations.
     */
    CPullTask();

    /**
     * The before-events stage's task body: the owner's pull phase, then stay
     * scheduled.
     */
    int Execute() override
    {
      static_cast<T*>(this)->PullTask();
      return 1;
    }
  };

  template <class T>
  /**
   * Builds a `CTaskThread` on the before-events stage and links this task as the
   * thread top, preserving existing subtask chaining.
   */
  CPullTask<T>::CPullTask()
    : CTask(new CTaskThread(&WIN_GetBeforeEventsStage()), false)
  {}

  /**
   * Materializes the startup `CTaskTypeInfo` descriptor.
   */
  void register_CTaskTypeInfo();
} // namespace moho
