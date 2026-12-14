// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "CTaskThread.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <exception>
#include <new>
#include <string>
#include <stdexcept>
#include <typeinfo>
#include <utility>

#include "CTask.h"
#include "gpg/core/containers/ArchiveSerialization.h"
#include "gpg/core/containers/String.h"
#include "gpg/core/profiling/Profiler.h"
#include "gpg/core/reflection/Reflection.h"
#include "gpg/core/reflection/SerializationError.h"
#include "gpg/core/utils/Global.h"
#include "gpg/core/utils/Logging.h"
#include "moho/console/CConCommand.h"
#include "moho/core/MemoryPool.h"
#include "moho/misc/StatItem.h"

using namespace moho;

gpg::RType* CTaskThread::sType = nullptr;
gpg::RType* CTaskThread::sPointerType = nullptr;
gpg::RType* CTaskStage::sType = nullptr;
moho::CTaskStage* moho::sUserStage = nullptr;

namespace
{

  template <class T>
  T* ReadTypedPointer(
    gpg::ReadArchive* archive,
    const gpg::RRef& ownerRef,
    gpg::RType* expectedType
  )
  {
    const gpg::TrackedPointerInfo tracked = gpg::ReadRawPointer(archive, ownerRef);
    if (!tracked.object) {
      return nullptr;
    }

    gpg::RRef source{};
    source.mObj = tracked.object;
    source.mType = tracked.type;
    const gpg::RRef upcast = gpg::REF_UpcastPtr(source, expectedType);
    if (upcast.mObj) {
      return static_cast<T*>(upcast.mObj);
    }

    const char* const expected = expectedType ? expectedType->GetName() : "<unknown>";
    const char* const actual = source.GetTypeName();
    const fa::string msg = gpg::STR_Printf(
      "Error detected in archive: expected a pointer to an object of type \"%s\" but got an object of type \"%s\" "
      "instead",
      expected ? expected : "<unknown>",
      actual ? actual : "null"
    );
    throw std::runtime_error(msg.c_str());
  }

  /**
   * Alias of FUN_0040B530 (non-canonical helper lane).
   *
   * What it does:
   * Loads an owned CTask pointer record used by task-stack payloads.
   */
  CTask* DeserializeOwnedTaskPointer(
    gpg::ReadArchive* archive,
    const gpg::RRef& ownerRef
  )
  {
    CTask* task = nullptr;
    (void)archive->ReadPointerOwned(&task, &ownerRef); // 0x0040B564: UNOWNED or a conflict, then 0x0040B611: OWNED
    return task;
  }

  /**
   * Alias of FUN_0040B640 (non-canonical helper lane).
   *
   * What it does:
   * Loads an unowned CTask pointer record used by task-stack payloads.
   */
  CTask* DeserializeWeakTaskPointer(
    gpg::ReadArchive* archive,
    const gpg::RRef& ownerRef
  )
  {
    return ReadTypedPointer<CTask>(archive, ownerRef, gpg::RTypeOf<CTask>());
  }

  /**
   * Address: 0x004096C0 (FUN_004096C0, func_WriteArchive_CTaskThreadTasks)
   *
   * What it does:
   * Writes task stack chain: [owns-flag,bool] + [task pointer] pairs, then
   * appends terminating null pointer record.
   */
  void SerializeTaskStack(
    gpg::WriteArchive* archive,
    CTaskThread* thread,
    const gpg::RRef& ownerRef
  )
  {
    for (CTask* task = thread->mTaskTop; task != nullptr; task = task->mSubtask) {
      archive->WriteBool(task->mAutoDelete);
      const gpg::RRef taskRef = gpg::MakeTypedRef(task, gpg::RTypeOf<CTask>());
      const gpg::TrackedPointerState state =
        task->mAutoDelete ? gpg::TrackedPointerState::Owned : gpg::TrackedPointerState::Unowned;
      gpg::WriteRawPointer(archive, taskRef, state, ownerRef);
    }

    archive->WriteBool(false);
    const gpg::RRef nullTaskRef = gpg::MakeTypedRef<CTask>(nullptr, gpg::RTypeOf<CTask>());
    gpg::WriteRawPointer(archive, nullTaskRef, gpg::TrackedPointerState::Unowned, ownerRef);
  }

  /**
   * Address: 0x00409750 (FUN_00409750, func_ReadArchive_CTaskThreadTasks)
   *
   * What it does:
   * Rebuilds task stack chain by reading [owns-flag,bool] + [task pointer]
   * records until null pointer terminator.
   */
  void DeserializeTaskStack(
    gpg::ReadArchive* archive,
    CTaskThread* thread,
    const gpg::RRef& ownerRef
  )
  {
    CTask** slot = &thread->mTaskTop;
    while (true) {
      bool ownsTask = false;
      archive->ReadBool(&ownsTask);

      CTask* const task =
        ownsTask ? DeserializeOwnedTaskPointer(archive, ownerRef) : DeserializeWeakTaskPointer(archive, ownerRef);
      *slot = task;
      if (!task) {
        break;
      }

      task->mAutoDelete = ownsTask;
      task->mOwnerThread = thread;
      slot = &task->mSubtask;
    }
  }

  /**
   * Address: 0x0040D7D0 (FUN_0040D7D0, gpg::RRef::Upcast_CTaskStage)
   *
   * What it does:
   * Upcasts one reflected reference lane to `CTaskStage` and returns the
   * resulting object pointer (or null on mismatch).
   */
  [[nodiscard]] CTaskStage* UpcastCTaskStageRef(
    const gpg::RRef& source
  )
  {
    const gpg::RRef upcast = gpg::REF_UpcastPtr(source, gpg::RTypeOf<CTaskStage>());
    return static_cast<CTaskStage*>(upcast.mObj);
  }

  /**
   * Alias of FUN_0040D650 (non-canonical helper lane).
   */
  CTaskStage* DeserializeTaskStagePointer(
    gpg::ReadArchive* archive,
    const gpg::RRef& ownerRef
  )
  {
    const gpg::TrackedPointerInfo tracked = gpg::ReadRawPointer(archive, ownerRef);
    if (!tracked.object) {
      return nullptr;
    }

    gpg::RRef source{};
    source.mObj = tracked.object;
    source.mType = tracked.type;
    CTaskStage* const stage = UpcastCTaskStageRef(source);
    if (stage) {
      return stage;
    }

    const char* const expected = gpg::RTypeOf<CTaskStage>() ? gpg::RTypeOf<CTaskStage>()->GetName() : "<unknown>";
    const char* const actual = source.GetTypeName();
    const fa::string msg = gpg::STR_Printf(
      "Error detected in archive: expected a pointer to an object of type \"%s\" but got an object of type \"%s\" "
      "instead",
      expected ? expected : "<unknown>",
      actual ? actual : "null"
    );
    throw std::runtime_error(msg.c_str());
  }

  /**
   * Address: 0x0040C1B0 (FUN_0040C1B0, gpg::RRef::Upcast_CTaskThread)
   *
   * What it does:
   * Upcasts one reflected reference lane to `CTaskThread` and returns the
   * resulting object pointer (or null on mismatch).
   */
  [[nodiscard]] CTaskThread* UpcastCTaskThreadRef(
    const gpg::RRef& source
  )
  {
    const gpg::RRef upcast = gpg::REF_UpcastPtr(source, gpg::RTypeOf<CTaskThread>());
    return static_cast<CTaskThread*>(upcast.mObj);
  }

  /**
   * Alias of FUN_0040B800 (non-canonical helper lane).
   *
   * What it does:
   * Reads one tracked pointer lane, enforces owned-pointer transition
   * (`Unowned -> Owned`), and upcasts to `CTaskThread`.
   */
  CTaskThread* ReadOwnedTaskThreadPointer(
    gpg::ReadArchive* archive,
    const gpg::RRef& ownerRef
  )
  {
    gpg::TrackedPointerInfo& tracked = gpg::ReadRawPointer(archive, ownerRef);
    if (!tracked.object) {
      return nullptr;
    }

    if (tracked.state != gpg::TrackedPointerState::Unowned) {
      throw gpg::SerializationError("Ownership conflict while loading archive");
    }

    gpg::RRef source{};
    source.mObj = tracked.object;
    source.mType = tracked.type;
    CTaskThread* const thread = UpcastCTaskThreadRef(source);
    if (!thread) {
      const char* const expected = gpg::RTypeOf<CTaskThread>()->GetName();
      const char* const actual = source.GetTypeName();
      const fa::string msg = gpg::STR_Printf(
        "Error detected in archive: expected a pointer to an object of type \"%s\" but got an object of type \"%s\" "
        "instead",
        expected ? expected : "CTaskThread",
        actual ? actual : "null"
      );
      throw gpg::SerializationError(msg.c_str());
    }

    tracked.state = gpg::TrackedPointerState::Owned;
    return thread;
  }

  /**
   * Address: 0x0040BC20 (FUN_0040BC20, func_RRefCTaskThread)
   */
  gpg::RRef SerializeTaskThreadPointer(
    const CTaskThread* thread
  )
  {
    return gpg::MakeTypedRef(const_cast<CTaskThread*>(thread), gpg::RTypeOf<CTaskThread>());
  }

  void InitializeTaskStage(
    CTaskStage* const stage
  )
  {
    if (!stage) {
      return;
    }
    new (stage) CTaskStage();
  }

  gpg::RRef MakeTaskStageRef(
    CTaskStage* const stage
  )
  {
    gpg::RRef out{};
    out.mObj = stage;
    out.mType = gpg::RTypeOf<CTaskStage>();
    return out;
  }

  /**
   * Address: 0x0040B140 (FUN_0040B140, sub_40B140)
   */
  gpg::RRef NewTaskStageRef()
  {
    CTaskStage* const stage = static_cast<CTaskStage*>(::operator new(sizeof(CTaskStage), std::nothrow));
    InitializeTaskStage(stage);
    return MakeTaskStageRef(stage);
  }

  /**
   * Address: 0x0040B190 (FUN_0040B190, sub_40B190)
   */
  void DeleteTaskStage(
    void* const object
  )
  {
    delete static_cast<CTaskStage*>(object);
  }

  /**
   * Address: 0x0040B1B0 (FUN_0040B1B0, sub_40B1B0)
   */
  gpg::RRef ConstructTaskStageRef(
    void* const object
  )
  {
    auto* const stage = static_cast<CTaskStage*>(object);
    InitializeTaskStage(stage);
    return MakeTaskStageRef(stage);
  }

  /**
   * Address: 0x0040B1F0 (FUN_0040B1F0, sub_40B1F0)
   */
  void DestroyTaskStageOnly(
    void* const object
  )
  {
    static_cast<CTaskStage*>(object)->~CTaskStage();
  }

  void PopTaskStack(
    CTaskThread* const thread
  )
  {
    while (thread->mTaskTop != nullptr) {
      CTask* const task = thread->mTaskTop;
      thread->mTaskTop = task->mSubtask;
      const bool autoDelete = task->mAutoDelete;
      task->mSubtask = nullptr;
      task->mOwnerThread = nullptr;
      if (autoDelete) {
        delete task;
      }
    }
  }

  /**
   * Address: 0x004091F0 (FUN_004091F0, func_Dispatch)
   *
   * What it does:
   * Per-thread task scheduler step. Executes top task, handles completion/
   * staging return codes, exception fallback, and pending-frame throttling.
   */
  int RunThreadUserFrameStep(
    CTaskThread* const thread
  )
  {
    if (!thread) {
      return -1;
    }

    if (--thread->mPendingFrames > 0) {
      return 0;
    }

    while (true) {
      CTask* const task = thread->mTaskTop;
      if (!task) {
        return -1;
      }

      bool wasDestroyed = false;
      task->mDestroyFlag = &wasDestroyed;

      int executeResult = 0;
      try {
        // Profile builds: one zone per task type, so a stage's time splits by what ran.
        SCFA_PROFILE_ZONE_TRANSIENT(typeid(*task).name());
        executeResult = task->Execute();
      } catch (const std::exception& ex) {
        gpg::Warnf("Unhandled error -- aborting thread: %s", ex.what());
        executeResult = -3;
      } catch (...) {
        gpg::Warnf("Unhandled error -- aborting thread: %s", "<unknown>");
        executeResult = -3;
      }

      if (!wasDestroyed) {
        task->mDestroyFlag = nullptr;
      }

      switch (executeResult) {
      case -4:
        return -2;

      case -3:
        thread->Destroy();
        return -1;

      case -2:
        thread->Stage();
        return 0;

      case -1: {
        CTask** slot = &thread->mTaskTop;
        while (*slot != task) {
          slot = &(*slot)->mSubtask;
        }

        *slot = task->mSubtask;
        const bool autoDelete = task->mAutoDelete;
        task->mSubtask = nullptr;
        task->mOwnerThread = nullptr;
        if (autoDelete) {
          delete task;
        }
        continue;
      }

      case 0:
        thread->mPendingFrames = 0;
        if (thread->mStaged) {
          return 0;
        }
        continue;

      case 1:
        thread->mPendingFrames = 1;
        return 0;

      default:
        thread->mPendingFrames = executeResult - 1;
        return 0;
      }
    }
  }

} // namespace

/**
 * Address: 0x0040CF90 (FUN_0040CF90, Moho::CTaskThread::MemberDeserialize)
 *
 * What it does:
 * Loads stage pointer, pending-frame counter, staged flag, and task stack.
 */
void CTaskThread::MemberDeserialize(
  gpg::ReadArchive* const archive,
  const int,
  const gpg::RRef& ownerRef
)
{
  mStage = DeserializeTaskStagePointer(archive, ownerRef);
  archive->ReadInt(&mPendingFrames);
  archive->ReadBool(&mStaged);
  DeserializeTaskStack(archive, this, ownerRef);
}

/**
 * Address: 0x0040CFE0 (FUN_0040CFE0, Moho::CTaskThread::MemberSerialize)
 *
 * What it does:
 * Saves stage pointer, pending-frame counter, staged flag, and task stack.
 */
void CTaskThread::MemberSerialize(
  gpg::WriteArchive* const archive,
  const int,
  const gpg::RRef& ownerRef
)
{
  archive->WritePointer<moho::CTaskStage>(mStage, gpg::TrackedPointerState::Unowned, ownerRef);
#if SCFA_ARCH_64BIT
  // sim_SubsetTimedWaits: a thread asleep in a wait is written with the frames it would have left in the walk.
  archive->WriteInt(mAsleep && mSleepDue != 0u && mStage != nullptr ? mStage->TimedPendingNow(this) : mPendingFrames);
#else
  archive->WriteInt(mPendingFrames);
#endif
  archive->WriteBool(mStaged);
  SerializeTaskStack(archive, this, ownerRef);
}

/**
 * Address: 0x0040C5F0 (FUN_0040C5F0, Moho::CTaskThread::GetPointerType)
 */
gpg::RType* CTaskThread::GetPointerType()
{
  gpg::RType* cached = sPointerType;
  if (!cached) {
    cached = gpg::LookupRType(typeid(CTaskThread*));
    sPointerType = cached;
  }
  return cached;
}

#if SCFA_ARCH_64BIT
namespace moho
{
  bool task_WalkAhead = true;
  TConVar<bool> gTConVar_task_WalkAhead(
    "task_WalkAhead",
    "A task stage's walk loads the threads and tasks a few places ahead (same order).",
    &task_WalkAhead
  );

  bool task_WalkAheadWide = true;
  TConVar<bool> gTConVar_task_WalkAheadWide(
    "task_WalkAheadWide",
    "With task_WalkAhead: the walk also asks for the three lines after each task's first one (an entity's task is "
    "inside the entity, so these are its first fields) (same order).",
    &task_WalkAheadWide
  );

  bool task_WalkAheadWider = true;
  TConVar<bool> gTConVar_task_WalkAheadWider(
    "task_WalkAheadWider",
    "With task_WalkAheadWide: the three lines after those as well (same order).",
    &task_WalkAheadWider
  );

  bool sim_TaskSleep = true;
  TConVar<bool> gTConVar_sim_TaskSleep(
    "sim_TaskSleep",
    "A task whose next runs would do nothing (an idle land navigator) leaves its stage's walk until something wakes "
    "it, and rejoins the walk at its own place (same order, same results).",
    &sim_TaskSleep
  );

  bool sim_TaskSleepCheck = false;
  TConVar<bool> gTConVar_sim_TaskSleepCheck(
    "sim_TaskSleepCheck",
    "Check mode for sim_TaskSleep: no task leaves the walk; a task that would be asleep and runs as if woken without a "
    "wake is logged (TASKSLEEP-CHECK).",
    &sim_TaskSleepCheck
  );

  bool sim_EntitySubsets = true;
  TConVar<bool> gTConVar_sim_EntitySubsets(
    "sim_EntitySubsets",
    "Per-tick walks visit only the members of persistent ordered subsets that have work this tick "
    "(sim_SubsetTimedWaits, "
    "sim_SubsetUnitCap); same visits, order and results.",
    &sim_EntitySubsets
  );

  bool sim_EntitySubsetsCheck = false;
  TConVar<bool> gTConVar_sim_EntitySubsetsCheck(
    "sim_EntitySubsetsCheck",
    "Check mode for sim_EntitySubsets: the full walks run and every difference from what the subsets would do is "
    "logged (SUBSETS-CHECK).",
    &sim_EntitySubsetsCheck
  );

  bool sim_SubsetTimedWaits = true;
  TConVar<bool> gTConVar_sim_SubsetTimedWaits(
    "sim_SubsetTimedWaits",
    "With sim_EntitySubsets: a task thread waiting more than one frame leaves its stage's walk and rejoins it at its "
    "own "
    "place in the walk at which its wait ends, or when something writes its wait (same order, same results).",
    &sim_SubsetTimedWaits
  );

  bool sim_TaskThreadPool = true;
  TConVar<bool> gTConVar_sim_TaskThreadPool(
    "sim_TaskThreadPool",
    "Task threads come from one dense pool of cache-line blocks (read once, at the first thread).",
    &sim_TaskThreadPool
  );

  namespace
  {
    /// The pool, latched at the first thread: on, every thread of this size comes from it. UI stages create threads
    /// on the main thread while the sim creates its own, so the pool takes a spin lock. Never freed: threads of
    /// static stages die after every destructor order guarantee.
    struct STaskThreadPool
    {
      std::atomic_flag mLock = ATOMIC_FLAG_INIT;
      MemoryPool* mPool = nullptr;
      int mState = -1; // -1 not decided, 0 off, 1 on
    };

    STaskThreadPool& TaskThreadPool() noexcept
    {
      static STaskThreadPool sPool;
      return sPool;
    }

    class CPoolLock
    {
    public:
      explicit CPoolLock(
        STaskThreadPool& pool
      ) noexcept
        : mPool(pool)
      {
        while (mPool.mLock.test_and_set(std::memory_order_acquire)) {}
      }
      ~CPoolLock()
      {
        mPool.mLock.clear(std::memory_order_release);
      }
      CPoolLock(const CPoolLock&) = delete;
      CPoolLock& operator=(const CPoolLock&) = delete;

    private:
      STaskThreadPool& mPool;
    };
  } // namespace

  void* CTaskThread::operator new(
    const std::size_t size
  )
  {
    if (size == sizeof(CTaskThread)) {
      STaskThreadPool& pool = TaskThreadPool();
      const CPoolLock lock(pool);
      if (pool.mState < 0) {
        pool.mState = sim_TaskThreadPool ? 1 : 0;
        if (pool.mState == 1) {
          pool.mPool = new MemoryPool(sizeof(CTaskThread), 2048u);
        }
      }
      if (pool.mState == 1) {
        if (void* const block = pool.mPool->Allocate()) {
          return block;
        }
        throw std::bad_alloc();
      }
    }
    return ::operator new(size);
  }

  void* CTaskThread::operator new(
    const std::size_t size,
    const std::nothrow_t&
  ) noexcept
  {
    try {
      return CTaskThread::operator new(size);
    } catch (...) {
      return nullptr;
    }
  }

  void CTaskThread::operator delete(
    void* const block
  ) noexcept
  {
    if (block == nullptr) {
      return;
    }
    STaskThreadPool& pool = TaskThreadPool();
    {
      const CPoolLock lock(pool);
      if (pool.mState == 1 && pool.mPool->Owns(block)) {
        pool.mPool->Deallocate(block);
        return;
      }
    }
    ::operator delete(block);
  }

  void CTaskThread::operator delete(
    void* const block,
    const std::nothrow_t&
  ) noexcept
  {
    CTaskThread::operator delete(block);
  }
} // namespace moho

namespace
{
  /// One running walk: the threads it visited last. Each visit tells the one that far back who came behind it, and
  /// loads what the visited one was told in the last walk. The lists hardly change between two walks.
  class WalkTrail
  {
  public:
    WalkTrail() noexcept
      : mOuter(std::exchange(tInnermost, this))
    {}
    ~WalkTrail()
    {
      tInnermost = mOuter;
    }
    WalkTrail(const WalkTrail&) = delete;
    WalkTrail& operator=(const WalkTrail&) = delete;

    void Visit(
      CTaskThread* const thread
    ) noexcept
    {
      if (!task_WalkAhead) {
        return;
      }
      __builtin_prefetch(thread->mAheadThread);
      __builtin_prefetch(thread->mAheadTask);
      if (task_WalkAheadWide && thread->mAheadTask != nullptr) {
        // The lines after the task's: an entity's task sits in the entity's first lines, so these hold the
        // identity, transforms and hint bytes its tick reads first.
        const char* const task = static_cast<const char*>(thread->mAheadTask);
        __builtin_prefetch(task + 64);
        __builtin_prefetch(task + 128);
        __builtin_prefetch(task + 192);
        if (task_WalkAheadWider) {
          __builtin_prefetch(task + 256);
          __builtin_prefetch(task + 320);
          __builtin_prefetch(task + 384);
        }
      }
      CTaskThread*& slot = mThreads[mNext];
      mNext = (mNext + 1u) % mThreads.size();
      if (slot != nullptr) {
        if (slot->mAheadThread != thread) {
          slot->mAheadThread = thread;
        }
        if (slot->mAheadTask != thread->mTaskTop) {
          slot->mAheadTask = thread->mTaskTop;
        }
      }
      slot = thread;
    }

    /// A dying thread leaves every running walk's trail.
    static void Forget(
      const CTaskThread* const thread
    ) noexcept
    {
      for (WalkTrail* trail = tInnermost; trail != nullptr; trail = trail->mOuter) {
        for (CTaskThread*& slot : trail->mThreads) {
          if (slot == thread) {
            slot = nullptr;
          }
        }
      }
    }

  private:
    static thread_local WalkTrail* tInnermost;

    std::array<CTaskThread*, 8> mThreads{};
    std::size_t mNext = 0u;
    WalkTrail* mOuter;
  };

  thread_local WalkTrail* WalkTrail::tInnermost = nullptr;
} // namespace
#endif

/**
 * Address: 0x00409050 (FUN_00409050, ??0CTaskThread@Moho@@QAE@@Z)
 *
 * What it does:
 * Initializes thread state and links it into stage main thread list.
 */
CTaskThread::CTaskThread(
  CTaskStage* const stage
)
  : WeakObject()
  , mStage(stage)
  , mTaskTop(nullptr)
  , mPendingFrames(0)
  , mStaged(false)
{
#if SCFA_ARCH_64BIT
  stage->LinkLast(this);
#else
  ListLinkBefore(&stage->mThreads);
#endif
}

/**
 * Address: 0x00409580 (FUN_00409580)
 *
 * What it does:
 * Builds a stage-less thread for the serializer's construct callback: the
 * node links to itself, the `InstanceCounter<CTaskThread>` base counts it,
 * and the load fills in the rest. Formerly `InitializeTaskThreadStorage`,
 * which wrote the fields over raw storage and bumped the template's unused
 * `s_count` instead of the stat.
 */
CTaskThread::CTaskThread()
  : WeakObject()
  , mStage(nullptr)
  , mTaskTop(nullptr)
  , mPendingFrames(0)
  , mStaged(false)
{}

/**
 * Address: 0x004090E0 (FUN_004090E0, ??1CTaskThread@Moho@@QAE@@Z)
 *
 * What it does:
 * Clears owned task stack, detaches pending event links, and unlinks thread
 * from whichever intrusive list currently owns it.
 */
CTaskThread::~CTaskThread()
{
#if SCFA_ARCH_64BIT
  if ((mAsleep || mRejoin) && mStage != nullptr) {
    mStage->ForgetSleeper(this);
  }
#endif
  PopTaskStack(this);
#if SCFA_ARCH_64BIT
  WalkTrail::Forget(this);
#endif
  // The bases then run in reverse: `InstanceCounter` (0x0040913A), the
  // `WeakObject` drain (0x00409149), and the `TDatListItem` unlink.
}

/**
 * Address: 0x00409190 (FUN_00409190, ?Destroy@CTaskThread@Moho@@QAEPAVCTaskStage@2@XZ)
 *
 * What it does:
 * Clears task stack and returns staged threads back to the main stage list.
 */
CTaskStage* CTaskThread::Destroy() noexcept
{
#if SCFA_ARCH_64BIT
  TaskSleepWake(this); // no task left: the walk deletes it at its place
#endif
  PopTaskStack(this);
  mPendingFrames = 0;

  if (mStaged) {
    Unstage();
  }

  return mStage;
}

/**
 * Address: 0x004093E0 (FUN_004093E0, ?Stage@CTaskThread@Moho@@QAEXXZ)
 *
 * What it does:
 * Moves thread node from main list into staged list.
 */
void CTaskThread::Stage()
{
  if (mStaged) {
    return;
  }

#if SCFA_ARCH_64BIT
  if (mAsleep || mRejoin) {
    mStage->ForgetSleeper(this); // the staged list holds it now
  }
#endif
  ListLinkBefore(&mStage->mStagedThreads);
  mStaged = true;
}

/**
 * Address: 0x004091C0 (FUN_004091C0, ?Unstage@CTaskThread@Moho@@QAEXXZ)
 *
 * What it does:
 * Moves thread node from staged list back to main stage list.
 */
void CTaskThread::Unstage()
{
#if SCFA_ARCH_64BIT
  TaskSleepWake(this);
#endif
  if (!mStaged) {
    return;
  }

#if SCFA_ARCH_64BIT
  mStage->LinkLast(this);
#else
  ListLinkBefore(&mStage->mThreads);
#endif
  mStaged = false;
}

/**
 * Address: 0x00409910 (FUN_00409910, ??0CTaskStage@Moho@@QAE@@Z)
 *
 * What it does:
 * Initializes both intrusive thread-list sentinels and marks stage active.
 */
CTaskStage::CTaskStage()
{
  mThreads.mPrev = &mThreads;
  mThreads.mNext = &mThreads;
  mStagedThreads.mPrev = &mStagedThreads;
  mStagedThreads.mNext = &mStagedThreads;
  mActive = true;
}

/**
 * Address: 0x00409950 (FUN_00409950, ??1CTaskStage@Moho@@QAE@XZ)
 *
 * What it does:
 * Tears the stage down; `mStagedThreads` and `mThreads` then unlink as
 * members.
 */
CTaskStage::~CTaskStage()
{
  Teardown();
}

/**
 * Address: 0x004099C0 (FUN_004099C0, sub_4099C0)
 *
 * What it does:
 * Marks stage inactive and destroys all thread nodes from both lists.
 */
#if SCFA_ARCH_64BIT
namespace
{
  /// Min-heap order for CTaskStage::mRejoinNow: the smallest place on top.
  struct LaterPlace
  {
    bool operator()(
      const CTaskThread* const a,
      const CTaskThread* const b
    ) const noexcept
    {
      return a->mOrderKey > b->mOrderKey;
    }
  };
} // namespace

void CTaskStage::LinkLast(
  CTaskThread* const thread
) noexcept
{
  thread->ListLinkBefore(&mThreads);
  thread->mOrderKey = mNextOrderKey++;
}

void CTaskStage::Wake(
  CTaskThread* const thread
)
{
  if (!thread->mAsleep) {
    return;
  }
  if (thread->mSleepDue != 0u) {
    // Asleep in a wait: the frames it would have left now, out of the timed sleepers.
    thread->mPendingFrames = TimedPendingNow(thread);
    mTimedSleepers.Remove(thread);
    thread->mSleepDue = 0u;
  } else {
    // Out of the sleepers (swap with the last one).
    CTaskThread* const last = mSleepers.back();
    mSleepers[thread->mSleepIndex] = last;
    last->mSleepIndex = thread->mSleepIndex;
    mSleepers.pop_back();
  }
  thread->mAsleep = false;
  thread->mRejoin = true;
  if (mWalking && thread->mOrderKey > mWalkKey) {
    mRejoinNow.push_back(thread); // the walk has not reached its place: it runs in this walk, as it would have
    std::push_heap(mRejoinNow.begin(), mRejoinNow.end(), LaterPlace{});
  } else {
    mRejoinNext.push_back(thread); // its place is behind the walk (or no walk runs): the next walk
  }
}

void CTaskStage::ForgetSleeper(
  CTaskThread* const thread
) noexcept
{
  if (thread->mAsleep) {
    if (thread->mSleepDue != 0u) {
      thread->mPendingFrames = TimedPendingNow(thread); // a staged thread keeps the count it would have
      mTimedSleepers.Remove(thread);
      thread->mSleepDue = 0u;
    } else {
      CTaskThread* const last = mSleepers.back();
      mSleepers[thread->mSleepIndex] = last;
      last->mSleepIndex = thread->mSleepIndex;
      mSleepers.pop_back();
    }
    thread->mAsleep = false;
  }
  if (thread->mRejoin) {
    // A heap stays a heap when an element is replaced by a larger key and sifted; simpler: drop and rebuild.
    for (std::vector<CTaskThread*>* const queue : {&mRejoinNow, &mRejoinNext}) {
      const auto found = std::find(queue->begin(), queue->end(), thread);
      if (found != queue->end()) {
        queue->erase(found);
      }
    }
    std::make_heap(mRejoinNow.begin(), mRejoinNow.end(), LaterPlace{});
    thread->mRejoin = false;
  }
}

void CTaskStage::FlushSleepers()
{
  std::vector<CTaskThread*> back;
  back.reserve(mSleepers.size() + mTimedSleepers.Size() + mRejoinNow.size() + mRejoinNext.size());
  for (CTaskThread* const thread : mSleepers) {
    thread->mAsleep = false;
    back.push_back(thread);
  }
  const std::size_t timedFrom = back.size();
  mTimedSleepers.TakeAll(back);
  for (std::size_t i = timedFrom; i < back.size(); ++i) {
    CTaskThread* const thread = back[i];
    thread->mPendingFrames = TimedPendingNow(thread);
    thread->mSleepDue = 0u;
    thread->mAsleep = false;
  }
  for (std::vector<CTaskThread*>* const queue : {&mRejoinNow, &mRejoinNext}) {
    for (CTaskThread* const thread : *queue) {
      thread->mRejoin = false;
      back.push_back(thread);
    }
  }
  mSleepers.clear();
  mRejoinNow.clear();
  mRejoinNext.clear();
  if (back.empty()) {
    return;
  }
  std::sort(back.begin(), back.end(), [](const CTaskThread* a, const CTaskThread* b) {
    return a->mOrderKey < b->mOrderKey;
  });
  // Merge into the main list, which is in place order.
  auto* const sentinel = static_cast<TDatListItem<CTaskThread, void>*>(&mThreads);
  auto* node = mThreads.mNext;
  for (CTaskThread* const thread : back) {
    while (node != sentinel && static_cast<CTaskThread*>(node)->mOrderKey < thread->mOrderKey) {
      node = node->mNext;
    }
    thread->ListLinkBefore(node);
  }
}

std::vector<CTaskTimedSleepers::SEntry>& CTaskTimedSleepers::ListOf(
  const std::uint32_t due
) noexcept
{
  return mWheel != nullptr ? (*mWheel)[due % kWheelSlots] : mFlat;
}

void CTaskTimedSleepers::Add(
  CTaskThread* const thread
)
{
  if (mWheel == nullptr && mCount >= kWheelFrom) {
    // Into the wheel: each thread to the bucket of its end.
    mWheel = std::make_unique<std::array<std::vector<SEntry>, kWheelSlots>>();
    for (const SEntry& entry : mFlat) {
      std::vector<SEntry>& bucket = (*mWheel)[entry.mDue % kWheelSlots];
      entry.mThread->mSleepIndex = static_cast<std::uint32_t>(bucket.size());
      bucket.push_back(entry);
    }
    mFlat.clear();
    mFlat.shrink_to_fit();
  }
  std::vector<SEntry>& list = ListOf(thread->mSleepDue);
  thread->mSleepIndex = static_cast<std::uint32_t>(list.size());
  list.push_back(SEntry{thread, thread->mSleepDue});
  if (mWheel == nullptr && thread->mSleepDue < mFlatNext) {
    mFlatNext = thread->mSleepDue;
  }
  ++mCount;
}

void CTaskTimedSleepers::Remove(
  CTaskThread* const thread
) noexcept
{
  std::vector<SEntry>& list = ListOf(thread->mSleepDue);
  const std::uint32_t at = thread->mSleepIndex;
  const SEntry last = list.back();
  list[at] = last;
  last.mThread->mSleepIndex = at;
  list.pop_back();
  --mCount;
}

void CTaskTimedSleepers::TakeFrom(
  std::vector<SEntry>& list,
  const std::uint32_t walk,
  std::vector<CTaskThread*>& out
)
{
  // Ended ones out; the rest keep their order, and only the moved ones learn their new slot.
  std::size_t kept = 0u;
  for (std::size_t i = 0u; i < list.size(); ++i) {
    const SEntry entry = list[i];
    if (entry.mDue <= walk) {
      out.push_back(entry.mThread);
      --mCount;
      continue;
    }
    if (kept != i) {
      list[kept] = entry;
      entry.mThread->mSleepIndex = static_cast<std::uint32_t>(kept);
    }
    ++kept;
  }
  list.resize(kept);
}

void CTaskTimedSleepers::TakeDue(
  const std::uint32_t walk,
  std::vector<CTaskThread*>& out
)
{
  if (mCount == 0u) {
    return;
  }
  if (mWheel != nullptr) {
    TakeFrom((*mWheel)[walk % kWheelSlots], walk, out);
    return;
  }
  if (walk < mFlatNext) {
    return;
  }
  TakeFrom(mFlat, walk, out);
  mFlatNext = UINT32_MAX;
  for (const SEntry& entry : mFlat) {
    if (entry.mDue < mFlatNext) {
      mFlatNext = entry.mDue;
    }
  }
}

void CTaskTimedSleepers::TakeAll(
  std::vector<CTaskThread*>& out
)
{
  for (const SEntry& entry : mFlat) {
    out.push_back(entry.mThread);
  }
  mFlat.clear();
  if (mWheel != nullptr) {
    for (std::vector<SEntry>& bucket : *mWheel) {
      for (const SEntry& entry : bucket) {
        out.push_back(entry.mThread);
      }
      bucket.clear();
    }
  }
  mFlatNext = UINT32_MAX;
  mCount = 0u;
}

void CTaskStage::SleepTimed(
  CTaskThread* const thread
)
{
  thread->ListUnlink();
  thread->mAsleep = true;
  // Its visits at the next walks would count the frames down; the one that takes the last runs it.
  thread->mSleepDue = mWalkCount + static_cast<std::uint32_t>(thread->mPendingFrames);
  mTimedSleepers.Add(thread);
}

int CTaskStage::TimedPendingNow(
  const CTaskThread* const thread
) const noexcept
{
  // The last walk that would have visited it: this one once the walk has passed its place, else the one before.
  const std::uint32_t lastVisit = mWalking && thread->mOrderKey > mWalkKey ? mWalkCount - 1u : mWalkCount;
  return static_cast<int>(thread->mSleepDue - lastVisit);
}
#endif

void CTaskStage::Teardown()
{
  mActive = false;
#if SCFA_ARCH_64BIT
  FlushSleepers();
#endif

  while (!mThreads.ListIsSingleton()) {
    auto* const thread = static_cast<CTaskThread*>(mThreads.mNext);
    delete thread;
  }

  while (!mStagedThreads.ListIsSingleton()) {
    auto* const thread = static_cast<CTaskThread*>(mStagedThreads.mNext);
    delete thread;
  }
}

/**
 * Address: 0x00409AC0 (FUN_00409AC0, sub_409AC0)
 *
 * What it does:
 * Executes frame-step for all main-list threads, applies staged/destroy
 * side effects, then splices processed list back before current main head.
 */
void CTaskStage::UserFrame()
{
  TDatList<CTaskThread, void> processed;
  auto* const stageSentinel = static_cast<TDatListItem<CTaskThread, void>*>(&mThreads);
  auto* const processedSentinel = static_cast<TDatListItem<CTaskThread, void>*>(&processed);

#if SCFA_ARCH_64BIT
  WalkTrail trail;
#endif
#if SCFA_ARCH_64BIT
  const bool timedWaits = sim_EntitySubsets && sim_SubsetTimedWaits;
  if ((!sim_TaskSleep && !mSleepers.empty()) || (!timedWaits && !mTimedSleepers.Empty())) {
    FlushSleepers(); // a switch went off: everyone back at their places
  }
  const bool timedCheck = timedWaits && sim_EntitySubsetsCheck;
  ++mWalkCount;
  // Threads woken since the last walk rejoin at their places in this one.
  for (CTaskThread* const thread : mRejoinNext) {
    mRejoinNow.push_back(thread);
    std::push_heap(mRejoinNow.begin(), mRejoinNow.end(), LaterPlace{});
  }
  mRejoinNext.clear();
  // Threads whose wait ends in this walk rejoin it too: the visit takes their last frame and runs them.
  if (!mTimedSleepers.Empty()) {
    thread_local std::vector<CTaskThread*> sEnded; // UI stages walk on the main thread
    sEnded.clear();
    mTimedSleepers.TakeDue(mWalkCount, sEnded);
    for (CTaskThread* const thread : sEnded) {
      thread->mPendingFrames = static_cast<int>(thread->mSleepDue - (mWalkCount - 1u)); // 1: this walk takes the last
      thread->mSleepDue = 0u;
      thread->mAsleep = false;
      thread->mRejoin = true;
      mRejoinNow.push_back(thread);
      std::push_heap(mRejoinNow.begin(), mRejoinNow.end(), LaterPlace{});
    }
  }
  mWalking = true;
  mWalkKey = 0;
#endif
  auto* stageNode = mThreads.mNext;
  while (true) {
#if SCFA_ARCH_64BIT
    CTaskThread* thread = nullptr;
    if (
      !mRejoinNow.empty() &&
      (stageNode == stageSentinel || mRejoinNow.front()->mOrderKey < static_cast<CTaskThread*>(stageNode)->mOrderKey)
    ) {
      std::pop_heap(mRejoinNow.begin(), mRejoinNow.end(), LaterPlace{});
      thread = mRejoinNow.back();
      mRejoinNow.pop_back();
      thread->mRejoin = false;
    } else if (stageNode != stageSentinel) {
      thread = static_cast<CTaskThread*>(stageNode);
    } else {
      break;
    }
    mWalkKey = thread->mOrderKey;
    thread->mSleepRequest = false;
    trail.Visit(thread);
#else
    if (stageNode == stageSentinel) {
      break;
    }
    auto* const thread = static_cast<CTaskThread*>(stageNode);
#endif
    thread->ListLinkBefore(&processed);

#if SCFA_ARCH_64BIT
    if (thread->mCheckDue != 0u) {
      // sim_EntitySubsetsCheck: a thread that would be asleep in a wait comes here with the frames it would have when
      // it rejoins; anything else wrote its wait without the wake that brings a sleeping thread back.
      const int expected = static_cast<int>(thread->mCheckDue - (mWalkCount - 1u));
      if (thread->mPendingFrames != expected) {
        static int sReported = 0;
        if (++sReported <= 20) {
          gpg::Warnf(
            "SUBSETS-CHECK: timed wait of a %s thread has %d frames, %d expected (walk %u)",
            thread->mTaskTop != nullptr ? typeid(*thread->mTaskTop).name() : "taskless",
            thread->mPendingFrames,
            expected,
            mWalkCount
          );
        }
      }
      thread->mCheckDue = 0u;
    }
#endif
    const int stepResult = RunThreadUserFrameStep(thread);
    if (stepResult == -2) {
#if SCFA_ARCH_64BIT
      LinkLast(thread);
#else
      thread->ListLinkBefore(&mThreads);
#endif
    } else if (stepResult == -1) {
      delete thread;
    }
#if SCFA_ARCH_64BIT
    else if (thread->mSleepRequest && stepResult == 0 && !thread->mStaged && thread->mPendingFrames == 1) {
      // Its task asked to sleep and the step left it waiting one frame (it ran and returned 1): out of the walk.
      thread->ListUnlink();
      thread->mAsleep = true;
      thread->mSleepIndex = static_cast<std::uint32_t>(mSleepers.size());
      mSleepers.push_back(thread);
    } else if (timedWaits && stepResult == 0 && !thread->mStaged && thread->mPendingFrames > 1) {
      // It waits more frames: its next visits would only count them down.
      if (timedCheck) {
        static bool sNoted = false;
        if (!sNoted) {
          sNoted = true;
          gpg::Logf("sim_EntitySubsetsCheck: comparing task waits with the walk\n");
        }
        thread->mCheckDue = mWalkCount + static_cast<std::uint32_t>(thread->mPendingFrames);
      } else {
        SleepTimed(thread);
      }
    }
#endif

    stageNode = mThreads.mNext;
  }
#if SCFA_ARCH_64BIT
  mWalking = false;
#endif

  auto* const localHead = processed.mNext;
  if (localHead != processedSentinel) {
    auto* const localTail = processed.mPrev;
    auto* const stageFirst = mThreads.mNext;
    auto* const stageBeforeFirst = stageFirst->mPrev;

    stageBeforeFirst->mNext = localHead;
    stageFirst->mPrev = localTail;
    localTail->mNext = stageFirst;
    localHead->mPrev = stageBeforeFirst;

    processed.mNext = processedSentinel;
    processed.mPrev = processedSentinel;
  }
}

/**
 * Address: 0x00409CE0 (FUN_00409CE0, Moho::CTaskStage::SerializeThreads)
 *
 * What it does:
 * Writes owned thread-pointer lanes for main list and staged list, each
 * terminated by a null pointer lane.
 */
void CTaskStage::SerializeThreads(
  gpg::WriteArchive* const archive
) const
{
#if SCFA_ARCH_64BIT
  const_cast<CTaskStage*>(this)->FlushSleepers(); // a save holds every thread at its place
#endif
  const gpg::RRef nullOwner{};
  for (const CTaskThread* const node : mThreads.owners()) {
    const gpg::RRef threadRef = SerializeTaskThreadPointer(node);
    gpg::WriteRawPointer(archive, threadRef, gpg::TrackedPointerState::Owned, nullOwner);
  }

  const gpg::RRef nullThread = SerializeTaskThreadPointer(nullptr);
  gpg::WriteRawPointer(archive, nullThread, gpg::TrackedPointerState::Owned, nullOwner);

  for (const CTaskThread* const node : mStagedThreads.owners()) {
    const gpg::RRef threadRef = SerializeTaskThreadPointer(node);
    gpg::WriteRawPointer(archive, threadRef, gpg::TrackedPointerState::Owned, nullOwner);
  }

  gpg::WriteRawPointer(archive, nullThread, gpg::TrackedPointerState::Owned, nullOwner);
}

/**
 * Address: 0x00409DB0 (FUN_00409DB0, Moho::CTaskStage::DeserializeThreads)
 *
 * What it does:
 * Reads owned thread-pointer lanes and relinks decoded nodes into stage main
 * list followed by stage staged-list.
 */
void CTaskStage::DeserializeThreads(
  gpg::ReadArchive* const archive
)
{
  const gpg::RRef nullOwner{};

  while (CTaskThread* const thread = ReadOwnedTaskThreadPointer(archive, nullOwner)) {
#if SCFA_ARCH_64BIT
    LinkLast(thread);
#else
    thread->ListLinkBefore(&mThreads);
#endif
  }

  while (CTaskThread* const thread = ReadOwnedTaskThreadPointer(archive, nullOwner)) {
    thread->ListLinkBefore(&mStagedThreads);
  }
}

/**
 * Address: 0x00408FA0 (FUN_00408FA0, scalar deleting destructor thunk)
 */
CTaskThreadTypeInfo::~CTaskThreadTypeInfo() = default;

/**
 * Address: 0x00408F90 (FUN_00408F90, ?GetName@CTaskThreadTypeInfo@Moho@@UBEPBDXZ)
 */
const char* CTaskThreadTypeInfo::GetName() const
{
  return "CTaskThread";
}

/**
 * Address: 0x00408F70 (FUN_00408F70, ?Init@CTaskThreadTypeInfo@Moho@@UAEXXZ)
 */
void CTaskThreadTypeInfo::Init()
{
  size_ = sizeof(CTaskThread);
  gpg::RType::Init();
  Finish();
}

/**
 * Address: 0x004097B0 (FUN_004097B0, ??0CTaskStageTypeInfo@Moho@@QAE@@Z)
 *
 * What it does:
 * Constructs and preregisters RTTI descriptor for `CTaskStage`.
 */
CTaskStageTypeInfo::CTaskStageTypeInfo()
  : gpg::RType()
{
  gpg::PreRegisterRType(typeid(CTaskStage), this);
}

/**
 * Address: 0x00409860 (FUN_00409860, scalar deleting destructor thunk)
 */
CTaskStageTypeInfo::~CTaskStageTypeInfo() = default;

/**
 * Address: 0x00409850 (FUN_00409850, ?GetName@CTaskStageTypeInfo@Moho@@UBEPBDXZ)
 */
const char* CTaskStageTypeInfo::GetName() const
{
  return "CTaskStage";
}

/**
 * Address: 0x00409810 (FUN_00409810, ?Init@CTaskStageTypeInfo@Moho@@UAEXXZ)
 */
void CTaskStageTypeInfo::Init()
{
  size_ = sizeof(CTaskStage);
  newRefFunc_ = &NewTaskStageRef;
  deleteFunc_ = &DeleteTaskStage;
  ctorRefFunc_ = &ConstructTaskStageRef;
  dtrFunc_ = &DestroyTaskStageOnly;
  gpg::RType::Init();
  Finish();
}

namespace moho
{
  /**
   * Address: 0x004094F0 (FUN_004094F0)
   */
  void CTaskThread::MemberConstruct(
    gpg::ReadArchive&,
    const int,
    const gpg::RRef&,
    gpg::SerConstructResult& result
  )
  {
    result.SetUnowned(gpg::MakeRRef(new CTaskThread()), 0u);
  }

  /**
   * `gpg::SerConstructHelper<CTaskThread>`, vtable 0x00E003DC.
   *
   * Address: 0x00BC3040 (FUN_00BC3040 -- constructs the global and registers its destructor.)
   * Address: 0x00BEE3A0 (FUN_00BEE3A0 -- the global's destructor.)
   * Address: 0x0040A630 (FUN_0040A630 -- `Init`.)
   * Address: 0x004094E0 (FUN_004094E0 -- `Construct`, a forward to `MemberConstruct`.)
   * Address: 0x0040B420 (FUN_0040B420 -- `Delete`.)
   */
  struct CTaskThreadConstruct : gpg::SerConstructHelper<CTaskThread>
  {};
} // namespace moho

namespace
{
  // Address: 0x010A67BC -- process-global `CTaskThreadConstruct` singleton.
  moho::CTaskThreadConstruct gCTaskThreadConstruct;
} // namespace

namespace moho
{
  /**
   * `gpg::SerSaveLoadHelper<CTaskThread>`, vtable 0x00E003EC.
   *
   * Address: 0x00BC3080 (FUN_00BC3080 -- constructs the global and registers its destructor.)
   * Address: 0x00BEE3D0 (FUN_00BEE3D0 -- the global's destructor.)
   * Address: 0x00409630 (FUN_00409630 -- an unreferenced out-of-line copy of the constructor.)
   * Address: 0x0040A6B0 (FUN_0040A6B0 -- `Init`.)
   * Address: 0x004095F0 (FUN_004095F0 -- `Deserialize`, a forward to `MemberDeserialize`.)
   * Address: 0x00409610 (FUN_00409610 -- `Serialize`, a forward to `MemberSerialize`.)
   */
  struct CTaskThreadSerializer : gpg::SerSaveLoadHelper<CTaskThread>
  {};
} // namespace moho

namespace
{
  // Address: 0x010A672C -- process-global `CTaskThreadSerializer` singleton.
  moho::CTaskThreadSerializer gCTaskThreadSerializer;
} // namespace

namespace moho
{
  /**
   * Inlined into `gpg::SerSaveLoadHelper<CTaskStage>::Deserialize` 0x00409BF0.
   */
  void CTaskStage::MemberDeserialize(
    gpg::ReadArchive* const archive
  )
  {

    archive->ReadBool(&mActive);
    DeserializeThreads(archive);
  }

  /**
   * Inlined into `gpg::SerSaveLoadHelper<CTaskStage>::Serialize` 0x00409C20.
   */
  void CTaskStage::MemberSerialize(
    gpg::WriteArchive* const archive
  )
  {

    archive->WriteBool(mActive);
    SerializeThreads(archive);
  }
} // namespace moho

namespace moho
{
  /**
   * `gpg::SerSaveLoadHelper<CTaskStage>`, vtable 0x00E0042C.
   *
   * Address: 0x00BC30E0 (FUN_00BC30E0 -- constructs the global and registers its destructor.)
   * Address: 0x00BEE460 (FUN_00BEE460 -- the global's destructor.)
   * Address: 0x0040A7F0 (FUN_0040A7F0 -- `Init`.)
   * Address: 0x00409BF0 (FUN_00409BF0 -- `Deserialize`, `MemberDeserialize` inlined.)
   * Address: 0x00409C20 (FUN_00409C20 -- `Serialize`, `MemberSerialize` inlined.)
   */
  struct CTaskStageSerializer : gpg::SerSaveLoadHelper<CTaskStage>
  {};
} // namespace moho

namespace
{
  // Address: 0x010A6834 -- process-global `CTaskStageSerializer` singleton.
  moho::CTaskStageSerializer gCTaskStageSerializer;
} // namespace
