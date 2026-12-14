// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>
#include <array>
#include <cstdint>
#include <memory>
#include <new>
#include <vector>

#include "gpg/core/reflection/Reflection.h"
#include "platform/PlatformDefines.h"
#include "moho/containers/TDatList.h"
#include "moho/misc/InstanceCounter.h"
#include "moho/misc/WeakPtr.h"

namespace gpg
{
  class SerConstructResult;
}

namespace moho
{
  class CTask;
  class CTaskThread;
  class CTaskStage;

  class CTaskThread : public TDatListItem<CTaskThread, void>, public WeakObject, InstanceCounter<CTaskThread>
  {
  public:
    static gpg::RType* sType;
    static gpg::RType* sPointerType;

    CTaskStage* mStage; // 0x0C
    CTask* mTaskTop;    // 0x10
    int mPendingFrames; // 0x14
    bool mStaged;       // 0x18
    // 0x19..0x1B: layout alignment bytes (no direct task-path field accesses recovered).
    std::uint8_t mAlignmentPad19[3];
#if SCFA_ARCH_64BIT
    // Engine addition (task_WalkAhead): the thread and its task that came a few places behind this one in the last
    // walk. Only the prefetch instruction gets them, so it does not matter whether they still exist.
    const void* mAheadThread = nullptr;
    const void* mAheadTask = nullptr;

    // Engine addition (sim_TaskSleep, 64-bit): the thread's place in its stage's walk (the main list is always in
    // this order), and whether it left the walk.
    std::uint64_t mOrderKey = 0;
    std::uint32_t mSleepIndex = 0; // its slot in the stage's sleepers while asleep
    bool mAsleep = false;          // out of the walk until a wake
    bool mRejoin = false;          // woken, waiting to rejoin the walk at its place
    bool mSleepRequest = false;    // set by its task's run: every run until a wake would do nothing
    bool mCheckAsleep = false;     // sim_TaskSleepCheck: it would be asleep (the walk still runs it)
    // Engine addition (sim_SubsetTimedWaits, 64-bit): asleep while it waits frames, the walk of its stage at which the
    // wait ends (0: an untimed sleep); in check mode, the walk at which it would run.
    std::uint32_t mSleepDue = 0;
    std::uint32_t mCheckDue = 0;

    /// Engine addition (sim_TaskThreadPool, 64-bit): threads come from one dense pool of cache-line blocks, so the
    /// stage walk, which visits every thread each step, reads a few packed pages instead of blocks spread over the
    /// heap.
    [[nodiscard]] static void* operator new(std::size_t size);
    [[nodiscard]] static void* operator new(std::size_t size, const std::nothrow_t&) noexcept;
    static void operator delete(void* block) noexcept;
    static void operator delete(void* block, const std::nothrow_t&) noexcept;
    static void* operator new(
      std::size_t,
      void* where
    ) noexcept
    {
      return where;
    }
    static void operator delete(
      void*,
      void*
    ) noexcept
    {}
#endif

    /**
     * Address: 0x004090E0 (FUN_004090E0, ??1CTaskThread@Moho@@QAE@@Z)
     *
     * What it does:
     * Clears task stack, unlinks pending event-link chain, and unlinks thread
     * node from whichever stage list currently owns it.
     */
    ~CTaskThread();

    /**
     * Address: 0x00409050 (FUN_00409050, ??0CTaskThread@Moho@@QAE@@Z)
     */
    CTaskThread(CTaskStage* stage);

    /**
     * Address: 0x00409580 (FUN_00409580)
     *
     * What it does:
     * Stage-less thread for the serializer's construct callback (0x004094F0),
     * which the load then fills in: self-linked node, no event links, the
     * `InstanceCounter<CTaskThread>` +1, every other field zero.
     */
    CTaskThread();

    /**
     * Address: 0x0040C5F0 (FUN_0040C5F0, Moho::CTaskThread::GetPointerType)
     *
     * What it does:
     * Lazily resolves and caches the reflection descriptor for `CTaskThread*`.
     */
    [[nodiscard]] static gpg::RType* GetPointerType();

    /**
     * Address: 0x00409190 (FUN_00409190, ?Destroy@CTaskThread@Moho@@QAEPAVCTaskStage@2@XZ)
     */
    CTaskStage* Destroy() noexcept;

    /**
     * Address: 0x004093E0 (FUN_004093E0, ?Stage@CTaskThread@Moho@@QAEXXZ)
     */
    void Stage();

    /**
     * Address: 0x004091C0 (FUN_004091C0, ?Unstage@CTaskThread@Moho@@QAEXXZ)
     */
    void Unstage();

    /// Engine addition: writes the frames the thread still waits (`mPendingFrames`). On 64-bit a thread that left its
    /// stage's walk comes back first (sim_TaskSleep, sim_SubsetTimedWaits), so the write lands on the count it would
    /// have in the walk.
    void SetPendingFrames(int frames);

    /**
     * Address: 0x004094F0 (FUN_004094F0)
     *
     * What it does:
     * Builds a new `CTaskThread` for an archive load and hands it back unowned; its
     * members are loaded over it afterwards.
     */
    static void
    MemberConstruct(gpg::ReadArchive& archive, int version, const gpg::RRef& ownerRef, gpg::SerConstructResult& result);

    /**
     * Address: 0x0040CF90 (FUN_0040CF90, Moho::CTaskThread::MemberDeserialize)
     *
     * What it does:
     * Loads stage pointer, pending-frame counter, staged flag, and task stack.
     */
    void MemberDeserialize(gpg::ReadArchive* archive, int version, const gpg::RRef& ownerRef);

    /**
     * Address: 0x0040CFE0 (FUN_0040CFE0, Moho::CTaskThread::MemberSerialize)
     *
     * What it does:
     * Saves stage pointer, pending-frame counter, staged flag, and task stack.
     */
    void MemberSerialize(gpg::WriteArchive* archive, int version, const gpg::RRef& ownerRef);
  };
  SCFA_LAYOUT_ASSERT(sizeof(CTaskThread) == 0x1C, "CTaskThread == 0x1C");
  SCFA_LAYOUT_ASSERT(offsetof(CTaskThread, mStage) == 0x0C, "CTaskThread::mStage offset must be 0x0C");
  SCFA_LAYOUT_ASSERT(offsetof(CTaskThread, mTaskTop) == 0x10, "CTaskThread::mTaskTop offset must be 0x10");
  SCFA_LAYOUT_ASSERT(offsetof(CTaskThread, mPendingFrames) == 0x14, "CTaskThread::mPendingFrames offset must be 0x14");
  SCFA_LAYOUT_ASSERT(offsetof(CTaskThread, mStaged) == 0x18, "CTaskThread::mStaged offset must be 0x18");

  class CTaskThreadTypeInfo : public gpg::RType
  {
  public:
    /**
     * Address: 0x00408FA0 (FUN_00408FA0, scalar deleting destructor thunk)
     * Slot: 2
     */
    ~CTaskThreadTypeInfo() override;

    /**
     * Address: 0x00408F90 (FUN_00408F90, ?GetName@CTaskThreadTypeInfo@Moho@@UBEPBDXZ)
     * Slot: 3
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Address: 0x00408F70 (FUN_00408F70, ?Init@CTaskThreadTypeInfo@Moho@@UAEXXZ)
     * Slot: 9
     */
    void Init() override;
  };

#if SCFA_ARCH_64BIT
  /**
   * Engine addition (sim_SubsetTimedWaits, 64-bit): a stage's threads asleep in a wait, by the walk at which each wait
   * ends. A few are one list, read only when the earliest end comes; more move into a wheel of buckets by that walk, so
   * each walk reads only the bucket of the waits that may end in it. Each thread's mSleepIndex is its slot in its list
   * or bucket and its mSleepDue the end, so a wake takes it out without reading the others.
   */
  class CTaskTimedSleepers
  {
  public:
    [[nodiscard]] bool Empty() const noexcept
    {
      return mCount == 0u;
    }
    [[nodiscard]] std::size_t Size() const noexcept
    {
      return mCount;
    }
    void Add(CTaskThread* thread);
    void Remove(CTaskThread* thread) noexcept;
    /// Moves the threads whose wait ends at or before walk `walk` to `out`. Called at every walk.
    void TakeDue(std::uint32_t walk, std::vector<CTaskThread*>& out);
    /// Moves every thread to `out`.
    void TakeAll(std::vector<CTaskThread*>& out);

  private:
    struct SEntry
    {
      CTaskThread* mThread;
      std::uint32_t mDue;
    };
    static constexpr std::size_t kWheelSlots = 64u;
    static constexpr std::size_t kWheelFrom = 64u;

    [[nodiscard]] std::vector<SEntry>& ListOf(std::uint32_t due) noexcept;
    void TakeFrom(std::vector<SEntry>& list, std::uint32_t walk, std::vector<CTaskThread*>& out);

    std::vector<SEntry> mFlat;
    std::unique_ptr<std::array<std::vector<SEntry>, kWheelSlots>> mWheel;
    std::size_t mCount = 0u;
    std::uint32_t mFlatNext = UINT32_MAX; // the list form: no wait ends before this walk
  };
#endif

  class CTaskStage
  {
  public:
    /**
     * What it does:
     * Saves this object's members. Inlined into `gpg::SerSaveLoadHelper<CTaskStage>::Serialize` 0x00409C20.
     */
    void MemberSerialize(gpg::WriteArchive* archive);

    /**
     * What it does:
     * Loads this object's members. Inlined into `gpg::SerSaveLoadHelper<CTaskStage>::Deserialize` 0x00409BF0.
     */
    void MemberDeserialize(gpg::ReadArchive* archive);

    static gpg::RType* sType;

    TDatList<CTaskThread, void> mThreads;       // 0x00
    TDatList<CTaskThread, void> mStagedThreads; // 0x08
    bool mActive{true};                         // 0x10
    // 0x11..0x13: layout alignment bytes (no direct task-path field accesses recovered).
    std::uint8_t mAlignmentPad11[3]{};
#if SCFA_ARCH_64BIT
    // Engine addition (sim_TaskSleep): threads whose task's runs would do nothing until something wakes them leave the
    // walk; a woken one rejoins it at its own place, so every run that happens comes in the order and frame it
    // would without them leaving.
    std::uint64_t mNextOrderKey = 1;
    std::uint64_t mWalkKey = 0;            // the place of the thread the walk is at
    bool mWalking = false;                 // in UserFrame
    std::vector<CTaskThread*> mSleepers;   // asleep, any order
    std::vector<CTaskThread*> mRejoinNow;  // woken behind the walk's place: rejoin this walk (min-heap by place)
    std::vector<CTaskThread*> mRejoinNext; // woken otherwise: rejoin the next walk
    // Engine addition (sim_SubsetTimedWaits): the threads that left the walk while they wait frames, and the count of
    // walks so far.
    CTaskTimedSleepers mTimedSleepers;
    std::uint32_t mWalkCount = 0;

    /// Links a thread at the end of the main list with the next place.
    void LinkLast(CTaskThread* thread) noexcept;
    /// A sleeping thread rejoins the walk at its place (this walk if the walk has not passed it, else the next).
    void Wake(CTaskThread* thread);
    /// Every sleeping and woken thread back in the main list at its place (before a save, a teardown, the switch off).
    void FlushSleepers();
    /// A thread being deleted leaves the stage's sleep lists.
    void ForgetSleeper(CTaskThread* thread) noexcept;
    /// A thread waiting frames leaves the walk (after its visit) until the walk at which its wait ends.
    void SleepTimed(CTaskThread* thread);
    /// The frames a thread asleep in a wait would have left now: the walks after the last one that would have
    /// visited it, up to the one at which it runs.
    [[nodiscard]] int TimedPendingNow(const CTaskThread* thread) const noexcept;
#endif

    /**
     * Address: 0x00409910 (FUN_00409910, ??0CTaskStage@Moho@@QAE@@Z)
     *
     * What it does:
     * Initializes both intrusive thread-list sentinels and marks stage active.
     */
    CTaskStage();

    /**
     * Address: 0x00409950 (FUN_00409950, ??1CTaskStage@Moho@@QAE@XZ)
     *
     * What it does:
     * Tears the stage down; the two thread lists then unlink as members.
     */
    ~CTaskStage();

    /**
     * Address: 0x004099C0 (FUN_004099C0)
     */
    void Teardown();

    /**
     * Address: 0x00409AC0 (FUN_00409AC0)
     *
     * What it does:
     * Runs one frame for staged task threads and reconciles stage lists.
     */
    void UserFrame();

    /**
     * Address: 0x00409CE0 (FUN_00409CE0, Moho::CTaskStage::SerializeThreads)
     *
     * What it does:
     * Writes owned thread-pointer lanes for main list and staged list, each
     * terminated by a null pointer lane.
     */
    void SerializeThreads(gpg::WriteArchive* archive) const;

    /**
     * Address: 0x00409DB0 (FUN_00409DB0, Moho::CTaskStage::DeserializeThreads)
     *
     * What it does:
     * Reads owned thread-pointer lanes and relinks decoded nodes into stage
     * main list followed by stage staged-list.
     */
    void DeserializeThreads(gpg::ReadArchive* archive);
  };

  /**
   * Address context:
   * - `0x008D1B57` (`CScApp::Main`) loads this global and dispatches one
   *   per-frame user task-stage update.
   */
  extern CTaskStage* sUserStage;

  class CTaskStageTypeInfo : public gpg::RType
  {
  public:
    /**
     * Address: 0x004097B0 (FUN_004097B0, ??0CTaskStageTypeInfo@Moho@@QAE@@Z)
     *
     * What it does:
     * Constructs and preregisters RTTI descriptor for `CTaskStage`.
     */
    CTaskStageTypeInfo();

    /**
     * Address: 0x00409860 (FUN_00409860, scalar deleting destructor thunk)
     * Slot: 2
     */
    ~CTaskStageTypeInfo() override;

    /**
     * Address: 0x00409850 (FUN_00409850, ?GetName@CTaskStageTypeInfo@Moho@@UBEPBDXZ)
     * Slot: 3
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Address: 0x00409810 (FUN_00409810, ?Init@CTaskStageTypeInfo@Moho@@UAEXXZ)
     * Slot: 9
     */
    void Init() override;
  };

  SCFA_LAYOUT_ASSERT(sizeof(CTaskThreadTypeInfo) == 0x64, "CTaskThreadTypeInfo size must be 0x64");
  SCFA_LAYOUT_ASSERT(sizeof(CTaskStage) == 0x14, "CTaskStage size must be 0x14");
  SCFA_LAYOUT_ASSERT(offsetof(CTaskStage, mThreads) == 0x00, "CTaskStage::mThreads offset must be 0x00");
  SCFA_LAYOUT_ASSERT(offsetof(CTaskStage, mStagedThreads) == 0x08, "CTaskStage::mStagedThreads offset must be 0x08");
  SCFA_LAYOUT_ASSERT(offsetof(CTaskStage, mActive) == 0x10, "CTaskStage::mActive offset must be 0x10");
  SCFA_LAYOUT_ASSERT(sizeof(CTaskStageTypeInfo) == 0x64, "CTaskStageTypeInfo size must be 0x64");

  /**
   * Address: 0x00BC3020 (FUN_00BC3020, register_CTaskThreadTypeInfo)
   *
   * What it does:
   * Materializes the startup `CTaskThreadTypeInfo` descriptor.
   */
  void register_CTaskThreadTypeInfo();

  /**
   * Address: 0x00BC30C0 (FUN_00BC30C0, register_CTaskStageTypeInfo)
   *
   * What it does:
   * Materializes the startup `CTaskStageTypeInfo` descriptor.
   */
  void register_CTaskStageTypeInfo();
#if SCFA_ARCH_64BIT
  extern bool sim_TaskSleep;
  extern bool sim_TaskSleepCheck;
  extern bool sim_EntitySubsets;
  extern bool sim_EntitySubsetsCheck;
  extern bool sim_SubsetTimedWaits;

  /// Engine addition (sim_TaskSleep): a thread that left the walk comes back (a no-op for one in the walk), and in
  /// check mode the thread no longer counts as asleep.
  inline void TaskSleepWake(
    CTaskThread* const thread
  )
  {
    if (thread == nullptr) {
      return;
    }
    thread->mCheckAsleep = false;
    thread->mCheckDue = 0;
    if (thread->mAsleep && thread->mStage != nullptr) {
      thread->mStage->Wake(thread);
    }
  }

  /// Engine addition (sim_TaskSleep): the running task's next runs, until a TaskSleepWake, would do nothing: the
  /// thread leaves the walk after this run (in check mode it stays and the task checks it).
  inline void TaskSleepRequest(
    CTaskThread* const thread
  ) noexcept
  {
    if (thread == nullptr) {
      return;
    }
    if (sim_TaskSleepCheck) {
      thread->mCheckAsleep = true;
    } else if (sim_TaskSleep) {
      thread->mSleepRequest = true;
    }
  }
#endif

  /**
   * Engine addition: lets a staged or sleeping thread run again on the next tick.
   */
  inline void WakeTaskThreadForImmediateTick(
    CTaskThread* const ownerThread
  )
  {
    if (ownerThread == nullptr) {
      return;
    }
#if SCFA_ARCH_64BIT
    TaskSleepWake(ownerThread);
#endif

    ownerThread->SetPendingFrames(0);
    if (ownerThread->mStaged) {
      ownerThread->Unstage();
    }
  }

  inline void CTaskThread::SetPendingFrames(
    const int frames
  )
  {
#if SCFA_ARCH_64BIT
    TaskSleepWake(this);
#endif
    mPendingFrames = frames;
  }
} // namespace moho
