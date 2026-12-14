// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/animation/PoseJobs.h"

#include <cstring>
#include <cstdint>
#include <typeinfo>
#include <vector>

#include "gpg/core/profiling/Profiler.h"
#include "gpg/core/utils/Global.h"
#include "gpg/core/utils/Logging.h"
#include "lua/LuaCallGate.h"
#include "moho/ai/CAimManipulator.h"
#include "moho/ai/CBuilderArmManipulator.h"
#include "moho/ai/EEconResourceTypeInfo.h"
#include "moho/ai/IAiBuilder.h"
#include "moho/animation/CAniActor.h"
#include "moho/animation/CAniPose.h"
#include "moho/animation/CAnimationManipulator.h"
#include "moho/animation/CRotateManipulator.h"
#include "moho/animation/CSlaveManipulator.h"
#include "moho/animation/CSlideManipulator.h"
#include "moho/animation/CStorageManipulator.h"
#include "moho/animation/CThrustManipulator.h"
#include "moho/animation/IAniManipulator.h"
#include "moho/collision/CCollisionManipulator.h"
#include "moho/console/CConCommand.h"
#include "moho/sim/CArmyImpl.h"
#include "moho/sim/CEconomy.h"
#include "moho/sim/SimJobStream.h"
#include "moho/sim/SimThreadRole.h"
#include "moho/sim/SimWorkerPool.h"
#include "moho/unit/CUnitMotion.h"
#include "moho/unit/core/Unit.h"

namespace moho
{
  bool sim_ParallelPose = true;
  TConVar<bool> gTConVar_sim_ParallelPose(
    "sim_ParallelPose",
    "Unit pose updates whose manipulators touch only their own unit run on sim workers (when "
    "sim_Workers > 0); same poses, same order of everything else.",
    &sim_ParallelPose
  );

  bool sim_PoseKindFast = true;
  TConVar<bool> gTConVar_sim_PoseKindFast(
    "sim_PoseKindFast",
    "64-bit, with sim_PoseSteadySkip: before an aim or builder arm manipulator runs, what it will write into the pose "
    "is read from its branches alone, without predicting its tracking step (same value).",
    &sim_PoseKindFast
  );
  bool sim_PoseKindFastCheck = false;
  TConVar<bool> gTConVar_sim_PoseKindFastCheck(
    "sim_PoseKindFastCheck",
    "With sim_PoseKindFast: also predict the step as before and log POSEKINDFAST mismatch lines when the two kinds "
    "differ.",
    &sim_PoseKindFastCheck
  );

  bool sim_ParallelPoseQuietAim = true;
  TConVar<bool> gTConVar_sim_ParallelPoseQuietAim(
    "sim_ParallelPoseQuietAim",
    "With sim_ParallelPose, a unit with an aim or builder arm manipulator is also queued on ticks where "
    "that manipulator has no target and starts or stops no tracking script (same poses).",
    &sim_ParallelPoseQuietAim
  );

  namespace
  {
    // Pose jobs held at once; at this many the stream is finished and started again. A heavy
    // 12-player beat queues ~1,800 between closes; small enough that the jobs and the ticket table
    // (128 KB) stay in cache, since every queued update looks its actor up.
    constexpr std::size_t kJobCapacity = 1u << 12;
    // Actor -> ticket table, open addressing; twice the job capacity keeps probes short.
    constexpr std::size_t kTableSize = kJobCapacity * 2u;

    struct SPoseJob
    {
      CAniActor* mActor = nullptr;
      VTransform mTransform{};
      SPoseJobInputs mInputs{};
    };

    struct STicketEntry
    {
      const CAniActor* mActor = nullptr;
      std::int32_t mTicket = 0;
    };

    struct SPoseJobs
    {
      std::vector<SPoseJob> mJobs = std::vector<SPoseJob>(kJobCapacity);
      std::size_t mJobCount = 0;
      std::vector<STicketEntry> mTable = std::vector<STicketEntry>(kTableSize);
      std::vector<std::size_t> mUsedSlots; // table entries to clear
      bool mGateSet = false;

      std::uint64_t mQueued = 0;
      std::uint64_t mInline = 0;
      std::uint64_t mStages = 0;

      // Jobs the sim thread ran or waited for, by who asked: a pose reader, an engine call from Lua
      // (the gate), or a close (end of stage A, a Lua collection, the stream full).
      std::uint64_t mReaderTaken = 0;
      std::uint64_t mGateTaken = 0;
      std::uint64_t mCloseTaken = 0;
    } sPoseJobs;

    /// Jobs the sim thread has stolen or waited for so far.
    [[nodiscard]] std::uint64_t TakenBySimThread() noexcept
    {
      const CSimJobStream::SStats& stats = CSimJobStream::Get().Stats();
      return stats.mStolen + stats.mWaited;
    }

    thread_local const SPoseJobInputs* tJobInputs = nullptr;

    [[nodiscard]] std::size_t SlotOf(
      const CAniActor* const actor
    ) noexcept
    {
      const auto bits = reinterpret_cast<std::uintptr_t>(actor);
      return static_cast<std::size_t>((bits >> 4) * 0x9E3779B97F4A7C15ull) & (kTableSize - 1u);
    }

    [[nodiscard]] STicketEntry* FindEntry(
      const CAniActor* const actor
    ) noexcept
    {
      for (std::size_t slot = SlotOf(actor);; slot = (slot + 1u) & (kTableSize - 1u)) {
        STicketEntry& entry = sPoseJobs.mTable[slot];
        if (entry.mActor == actor) {
          return &entry;
        }
        if (entry.mActor == nullptr) {
          return nullptr;
        }
      }
    }

    void RememberTicket(
      const CAniActor* const actor,
      const std::int32_t ticket
    )
    {
      for (std::size_t slot = SlotOf(actor);; slot = (slot + 1u) & (kTableSize - 1u)) {
        STicketEntry& entry = sPoseJobs.mTable[slot];
        if (entry.mActor == actor) {
          entry.mTicket = ticket;
          return;
        }
        if (entry.mActor == nullptr) {
          entry.mActor = actor;
          entry.mTicket = ticket;
          sPoseJobs.mUsedSlots.push_back(slot);
          return;
        }
      }
    }

    void RunPoseJob(
      void* const context
    )
    {
      const SPoseJob& job = *static_cast<const SPoseJob*>(context);
      tJobInputs = &job.mInputs;
      job.mActor->UpdateManipulators(job.mTransform);
      tJobInputs = nullptr;
    }

    /// Finishes every queued job, releases the workers, forgets the tickets.
    void CloseStream()
    {
      const std::uint64_t taken = TakenBySimThread();
      CSimJobStream::Get().Close();
      sPoseJobs.mCloseTaken += TakenBySimThread() - taken;
      for (const std::size_t slot : sPoseJobs.mUsedSlots) {
        sPoseJobs.mTable[slot] = STicketEntry{};
      }
      sPoseJobs.mUsedSlots.clear();
      sPoseJobs.mJobCount = 0;
      if (sPoseJobs.mGateSet) {
        LUA_SetCallGate(nullptr);
        sPoseJobs.mGateSet = false;
      }
    }

    /// Lua reaches engine state only through C functions and finalizers: queued pose updates
    /// finish first. A collection (null) also releases the workers, so its parallel mark and sweep
    /// can use them.
    void PoseJobsGate(
      const LuaCFunctionPtr function
    )
    {
      if (function == nullptr) {
        CloseStream();
        return;
      }
      if (!LUA_IsLibraryCFunction(function)) {
        const std::uint64_t taken = TakenBySimThread();
        CSimJobStream::Get().FinishAll();
        sPoseJobs.mGateTaken += TakenBySimThread() - taken;
      }
    }

    /// Rotate, Slide, Slave, Animation and Storage read their own pose plus the inputs
    /// SPoseJobInputs copies; Aim and BuilderArm do on the ticks `IsPoseJobQuiet` accepts; any
    /// other manipulator reads other units or calls Lua.
    [[nodiscard]] bool IsOwnPoseManipulator(
      const IAniManipulator& manipulator
    ) noexcept
    {
      // Descriptor addresses, not type_info::operator==, which falls back to strcmp on the names
      // for every type that differs (__std_type_info_compare). The exe holds one descriptor per
      // type; were there a second, the answer would be "no" and the unit would update serially.
      const std::type_info* const type = &typeid(manipulator);
      return type == &typeid(CRotateManipulator) || type == &typeid(CSlideManipulator) ||
        type == &typeid(CSlaveManipulator) || type == &typeid(CAnimationManipulator) ||
        type == &typeid(CStorageManipulator);
    }

    // Set by the last CanQueue walk (sim thread only): the unit walked; whether the actor has a
    // storage manipulator, the one reader of the army economy inputs; its aim manipulators.
    const Unit* sQueueUnit = nullptr;
    bool sSawStorage = false;
    std::uint32_t sAimCount = 0;
    SPoseJobAim sAims[kPoseJobMaxAims]{};

    /**
     * A manipulator no thread waits on, of an own-pose type or quiet this tick. With no waiters, a
     * signal only sets the manipulator's own `mTriggered` (CTaskEvent::EventSetSignaled); waiters
     * are added only by Lua's WaitFor, which the gate keeps out while jobs are pending.
     */
    [[nodiscard]] bool IsQueueable(
      const IAniManipulator& manipulator
    )
    {
      if (manipulator.mWaitLinks.mNext != &manipulator.mWaitLinks) {
        return false;
      }
      const std::type_info* const type = &typeid(manipulator);
      if (type == &typeid(CStorageManipulator)) {
        sSawStorage = true;
        return true;
      }
      if (!sim_ParallelPoseQuietAim) {
        return IsOwnPoseManipulator(manipulator);
      }
      if (type == &typeid(CAimManipulator)) {
        if (sAimCount == kPoseJobMaxAims) {
          return false;
        }
        SPoseJobAim& aim = sAims[sAimCount];
        aim.mManipulator = static_cast<const CAimManipulator*>(&manipulator);
        if (!aim.mManipulator->IsPoseJobQuiet(*sQueueUnit, aim.mTargetSet)) {
          return false;
        }
        ++sAimCount;
        return true;
      }
      if (type == &typeid(CBuilderArmManipulator)) {
        return static_cast<const CBuilderArmManipulator&>(manipulator).IsPoseJobQuiet(*sQueueUnit);
      }
      return IsOwnPoseManipulator(manipulator);
    }

    [[nodiscard]] bool CanQueue(
      const Unit& unit
    )
    {
      sQueueUnit = &unit;
      sSawStorage = false;
      // An 11-bone pose update allocates from the sim thread's block list in the sim's order (see SimBlockLane).
#if SCFA_ARCH_64BIT
      // sim_PoseLaneMirror: the unit's copy of the actor's lane flag (a line the motion tick already read), not the
      // pose's bone array, on the sim thread before every pose job.
      if (sim_PoseLaneMirror ? unit.mPoseInBinaryLane : unit.AniActor->mPoseInBinaryLane) {
        return false;
      }
#else
      if (
        const CAniPose* const pose = unit.AniActor->mPose.get();
        pose != nullptr && pose->mBones.size() == CAniPoseBoneArray::kBinaryLaneBones
      ) {
        return false;
      }
#endif
      sAimCount = 0;
      return unit.AniActor->AllEnabledManipulators(&IsQueueable);
    }

#if SCFA_ARCH_64BIT
    /// sim_PoseSleep: what `unit`'s actor's steady tests read of it (SPoseSleepInputs); zeros for a missing motion or
    /// builder, whose readers then change nothing.
    void CaptureSleepInputs(
      const Unit& unit,
      SPoseSleepInputs& inputs
    )
    {
      inputs.mTransform = unit.GetTransform();
      inputs.mLastOrient = unit.mVarDat.mLastTransform.orient_;
      inputs.mVelocity = unit.GetVelocity();
      if (unit.UnitMotion != nullptr) {
        inputs.mMotionForce = unit.UnitMotion->mForce;
        inputs.mMotionYawTorque = unit.UnitMotion->mTorque.y;
      }
      if (unit.AiBuilder != nullptr) {
        inputs.mBuilderAim = unit.AiBuilder->BuilderGetAimTarget();
        inputs.mBuilderOnTarget = unit.AiBuilder->BuilderGetOnTarget();
      }
      inputs.mUnitBits = POSE_SleepUnitBits(unit.IsDead(), unit.mUnitVarDat.mStunTicks != 0, unit.IsBeingBuilt());
    }

    /// Bit for bit, as the steady tests compare: a sign of zero or a NaN payload that changed counts.
    [[nodiscard]] bool SameSleepInputs(
      const SPoseSleepInputs& a,
      const SPoseSleepInputs& b
    ) noexcept
    {
      return std::memcmp(&a.mTransform, &b.mTransform, sizeof(VTransform)) == 0 &&
        std::memcmp(&a.mLastOrient, &b.mLastOrient, sizeof(Wm3::Quatf)) == 0 &&
        std::memcmp(&a.mVelocity, &b.mVelocity, sizeof(Wm3::Vec3f)) == 0 &&
        std::memcmp(&a.mMotionForce, &b.mMotionForce, sizeof(Wm3::Vector3f)) == 0 &&
        std::memcmp(&a.mMotionYawTorque, &b.mMotionYawTorque, sizeof(float)) == 0 &&
        std::memcmp(&a.mBuilderAim, &b.mBuilderAim, sizeof(Wm3::Vector3f)) == 0 && a.mUnitBits == b.mUnitBits &&
        a.mBuilderOnTarget == b.mBuilderOnTarget;
    }
#endif

    void CaptureInputs(
      const Unit& unit,
      SPoseJobInputs& inputs
    )
    {
      inputs.mUnit = &unit;
      inputs.mTransformOrient = unit.GetTransform().orient_;
      inputs.mVelocity = unit.GetVelocity();
      inputs.mCurOrient = unit.mVarDat.mCurTransform.orient_;
      inputs.mLastOrient = unit.mVarDat.mLastTransform.orient_;
      inputs.mBeingBuilt = unit.IsBeingBuilt();
      inputs.mDead = unit.IsDead();
      inputs.mStunned = unit.mUnitVarDat.mStunTicks != 0;
      inputs.mAimCount = sAimCount;
      for (std::uint32_t i = 0; i < sAimCount; ++i) {
        inputs.mAims[i] = sAims[i];
      }
      inputs.mHasEconomy = false;
      if (!sSawStorage) {
        return;
      }
      if (CArmyImpl* const army = unit.ArmyRef; army != nullptr) {
        if (const CEconomy* const economyInfo = army->GetEconomy(); economyInfo != nullptr) {
          inputs.mHasEconomy = true;
          inputs.mMaxStorageEnergy = economyInfo->mTotals.MaxStorageOf(ECON_ENERGY);
          inputs.mMaxStorageMass = economyInfo->mTotals.MaxStorageOf(ECON_MASS);
          inputs.mStoredEnergy = economyInfo->mTotals.mStored.ENERGY;
          inputs.mStoredMass = economyInfo->mTotals.mStored.MASS;
        }
      }
    }
  } // namespace

  const SPoseJobInputs* POSE_JobInputsFor(
    const Unit* const unit
  ) noexcept
  {
    const SPoseJobInputs* const inputs = tJobInputs;
    return (inputs != nullptr && inputs->mUnit == unit) ? inputs : nullptr;
  }

  const SPoseJobAim* POSE_JobAimFor(
    const CAimManipulator* const aim
  ) noexcept
  {
    const SPoseJobInputs* const inputs = tJobInputs;
    if (inputs == nullptr) {
      return nullptr;
    }
    for (std::uint32_t i = 0; i < inputs->mAimCount; ++i) {
      if (inputs->mAims[i].mManipulator == aim) {
        return &inputs->mAims[i];
      }
    }
    // CanQueue copied every enabled aim manipulator; only Lua enables one, and the gate keeps it out.
    gpg::Die("sim_ParallelPose: aim manipulator updated in a pose job it was not queued with");
  }

  bool POSE_JobsLikely() noexcept
  {
    return sim_ParallelPose && !IsSimWorkerThread() && CSimWorkerPool::ParallelEnabled();
  }

  bool POSE_InJob() noexcept
  {
    return tJobInputs != nullptr;
  }

  void POSE_UpdateManipulators(
    Unit& unit
  )
  {
    CAniActor* const actor = unit.AniActor;
#if SCFA_ARCH_64BIT
    // Engine addition (sim_PoseSleep): the last update was skipped as steady; while the world transform, the pose
    // (watched), what the steady tests read of the unit (SPoseSleepInputs) and everything that wakes it
    // (manipulators, scripts, the weapon's target) stay as they were, this one would be skipped too: no steady test,
    // no job.
    const bool sleepable = sim_PoseSleep && !actor->mPoseInBinaryLane; // an 11-bone pose never skips
    SPoseSleepInputs sleepInputs{};
    if (sleepable) {
      CaptureSleepInputs(unit, sleepInputs);
    }
    if (actor->mPoseAsleep) {
      if (
        sleepable && actor->mPoseWatched && actor->mPoseEdited == 0u &&
        SameSleepInputs(sleepInputs, actor->mPoseSleepInputs) &&
        std::memcmp(&actor->mSteadyWorld, &unit.mPendingTransform, sizeof(VTransform)) == 0 &&
        gAniBoneWriteHook == nullptr && gAniPoseUpdatedHook == nullptr
      ) {
        if (!sim_PoseSleepCheck) {
          return;
        }
        if (actor->WouldSkipAsSteady(unit.mPendingTransform)) {
          return;
        }
        static int sReported = 0;
        if (++sReported <= 30) {
          gpg::Warnf(
            "POSESLEEP-CHECK: unit 0x%08x asleep but its pose update would run (%s)",
            static_cast<unsigned>(unit.GetEntityId()),
            actor->WhyNotSteady(unit.mPendingTransform)
          );
        }
      }
      actor->mPoseAsleep = false;
    }
    if (sleepable) {
      actor->mPoseSleepInputs = sleepInputs;
    }
#endif
    const bool queueable =
      sim_ParallelPose && !IsSimWorkerThread() && CSimWorkerPool::ParallelEnabled() && CanQueue(unit);
    if (!queueable) {
      if (CSimJobStream::Get().IsOpen()) {
        ++sPoseJobs.mInline;
      }
      actor->UpdateManipulators(unit.mPendingTransform);
      return;
    }

    CSimJobStream& stream = CSimJobStream::Get();
    if (sPoseJobs.mJobCount == kJobCapacity) {
      CloseStream();
    }
    POSE_WaitFor(actor); // an earlier update of this actor still queued (not expected within a stage)

    SPoseJob& job = sPoseJobs.mJobs[sPoseJobs.mJobCount];
    job.mActor = actor;
    job.mTransform = unit.mPendingTransform;
    CaptureInputs(unit, job.mInputs);

    const std::int32_t ticket = stream.Enqueue(&RunPoseJob, &job);
    if (ticket == CSimJobStream::kRanInline) {
      ++sPoseJobs.mInline;
      return;
    }
    ++sPoseJobs.mJobCount;
    ++sPoseJobs.mQueued;
    RememberTicket(actor, ticket);
    if (!sPoseJobs.mGateSet) {
      LUA_SetCallGate(&PoseJobsGate);
      sPoseJobs.mGateSet = true;
    }
  }

  void POSE_WaitFor(
    const CAniActor* const actor
  )
  {
    // Inside a pose job (on a worker, or stolen by the sim thread) the job reads only its own pose,
    // which it is writing: waiting there would wait for itself.
    if (actor == nullptr || sPoseJobs.mJobCount == 0u || IsSimWorkerThread() || tJobInputs != nullptr) {
      return;
    }
    if (const STicketEntry* const entry = FindEntry(actor); entry != nullptr) {
      const std::uint64_t taken = TakenBySimThread();
      CSimJobStream::Get().Finish(entry->mTicket);
      sPoseJobs.mReaderTaken += TakenBySimThread() - taken;
    }
  }

  namespace
  {
#if SCFA_ARCH_64BIT
    /// A type whose `EvaluatePoseStep` reports both: steady, and the same writes as the last full update.
    template <class TManipulator>
    [[nodiscard]] bool EvaluatesSteady(
      const IAniManipulator& manipulator
    )
    {
      bool steady = false;
      const std::uint8_t kind = static_cast<const TManipulator&>(manipulator).EvaluatePoseStep(steady);
      return steady && kind != IAniManipulator::kPoseWriteUnknown && kind == manipulator.mPoseWriteKind;
    }
#endif

    template <class TManipulator>
    [[nodiscard]] std::uint8_t EvaluatedWriteKind(
      const IAniManipulator& manipulator
    )
    {
      bool steady = false;
      return static_cast<const TManipulator&>(manipulator).EvaluatePoseStep(steady);
    }
  } // namespace

  bool POSE_ManipulatorSteady(
    const IAniManipulator& manipulator
  )
  {
#if SCFA_ARCH_64BIT
    // Descriptor addresses, as in IsOwnPoseManipulator.
    const std::type_info* const type = &typeid(manipulator);
    if (type == &typeid(CAimManipulator)) {
      bool steady = false;
      const std::uint8_t kind = static_cast<const CAimManipulator&>(manipulator).EvaluatePoseStep(steady);
      return steady && kind != IAniManipulator::kPoseWriteUnknown && kind == manipulator.mPoseWriteKind;
    }
    if (type == &typeid(CAnimationManipulator)) {
      return static_cast<const CAnimationManipulator&>(manipulator).IsPoseSteady();
    }
    if (type == &typeid(CStorageManipulator)) {
      bool steady = false;
      const std::uint8_t kind = static_cast<const CStorageManipulator&>(manipulator).EvaluatePoseStep(steady);
      return steady && kind != IAniManipulator::kPoseWriteUnknown && kind == manipulator.mPoseWriteKind;
    }
    if (type == &typeid(CRotateManipulator)) {
      bool steady = false;
      const std::uint8_t kind = static_cast<const CRotateManipulator&>(manipulator).EvaluatePoseStep(steady);
      return steady && kind != IAniManipulator::kPoseWriteUnknown && kind == manipulator.mPoseWriteKind;
    }
    if (type == &typeid(CBuilderArmManipulator)) {
      return EvaluatesSteady<CBuilderArmManipulator>(manipulator);
    }
    if (type == &typeid(CSlideManipulator)) {
      return EvaluatesSteady<CSlideManipulator>(manipulator);
    }
    if (type == &typeid(CFootPlantManipulator)) {
      return EvaluatesSteady<CFootPlantManipulator>(manipulator);
    }
    if (type == &typeid(CCollisionManipulator)) {
      return EvaluatesSteady<CCollisionManipulator>(manipulator);
    }
    if (type == &typeid(CSlaveManipulator)) {
      return EvaluatesSteady<CSlaveManipulator>(manipulator);
    }
    if (type == &typeid(CThrustManipulator)) {
      return EvaluatesSteady<CThrustManipulator>(manipulator);
    }
#else
    (void)manipulator;
#endif
    return false;
  }

  std::uint8_t POSE_PoseWriteKindBefore(
    const IAniManipulator& manipulator,
    bool& outKnownAfter
  )
  {
    outKnownAfter = false;
    const std::type_info* const type = &typeid(manipulator);
    bool steady = false;
    // sim_PoseKindFast: the aim and builder arm kinds without the step prediction.
    const auto checkedKind = [&](const std::uint8_t fast, auto&& predicted) {
      if (sim_PoseKindFastCheck) {
        const std::uint8_t slow = predicted();
        if (slow != fast) {
          static std::uint32_t sMismatches = 0u;
          if (++sMismatches <= 50u) {
            gpg::Warnf(
              "POSEKINDFAST mismatch: %s kind %u, predicted %u",
              type->name(),
              static_cast<unsigned>(fast),
              static_cast<unsigned>(slow)
            );
          }
          return slow;
        }
      }
      return fast;
    };
    if (type == &typeid(CAimManipulator)) {
      const auto& aim = static_cast<const CAimManipulator&>(manipulator);
      if (sim_PoseKindFast) {
        return checkedKind(aim.PoseWriteKind(), [&] {
          return aim.EvaluatePoseStep(steady);
        });
      }
      return aim.EvaluatePoseStep(steady);
    }
    if (type == &typeid(CStorageManipulator)) {
      return static_cast<const CStorageManipulator&>(manipulator).EvaluatePoseStep(steady);
    }
    if (type == &typeid(CRotateManipulator)) {
      return static_cast<const CRotateManipulator&>(manipulator).EvaluatePoseStep(steady);
    }
    if (type == &typeid(CBuilderArmManipulator)) {
      if (sim_PoseKindFast) {
        return checkedKind(static_cast<const CBuilderArmManipulator&>(manipulator).PoseWriteKind(), [&] {
          return EvaluatedWriteKind<CBuilderArmManipulator>(manipulator);
        });
      }
      return EvaluatedWriteKind<CBuilderArmManipulator>(manipulator);
    }
    if (type == &typeid(CSlideManipulator)) {
      return EvaluatedWriteKind<CSlideManipulator>(manipulator);
    }
    if (type == &typeid(CFootPlantManipulator)) {
      return static_cast<const CFootPlantManipulator&>(manipulator).PoseWriteKind();
    }
    if (type == &typeid(CCollisionManipulator)) {
      return CCollisionManipulator::kPoseWriteNone;
    }
    if (type == &typeid(CSlaveManipulator)) {
      return EvaluatedWriteKind<CSlaveManipulator>(manipulator);
    }
    if (type == &typeid(CThrustManipulator)) {
      return EvaluatedWriteKind<CThrustManipulator>(manipulator);
    }
    if (type == &typeid(CAnimationManipulator)) {
      outKnownAfter = true;
    }
    return IAniManipulator::kPoseWriteUnknown;
  }

  std::uint8_t POSE_PoseWriteKindAfter(
    const IAniManipulator& manipulator
  )
  {
    if (&typeid(manipulator) == &typeid(CAnimationManipulator)) {
      return static_cast<const CAnimationManipulator&>(manipulator).PoseWriteKindOfLastUpdate();
    }
    return IAniManipulator::kPoseWriteUnknown;
  }

  void POSE_FinishStage()
  {
    if (!CSimJobStream::Get().IsOpen() && sPoseJobs.mJobCount == 0u) {
      return;
    }
    CloseStream();
    if ((++sPoseJobs.mStages % 1000u) == 0u) {
      const CSimJobStream::SStats& stats = CSimJobStream::Get().Stats();
      gpg::Logf(
        "sim_ParallelPose: %llu pose updates queued, %llu on the sim thread while jobs were pending; "
        "of the queued, sim thread ran %llu and waited for %llu (%.1f ms); taken for readers %llu, "
        "engine calls from Lua %llu, closes %llu; %llu worker wake calls, %llu stream opens",
        static_cast<unsigned long long>(sPoseJobs.mQueued),
        static_cast<unsigned long long>(sPoseJobs.mInline),
        static_cast<unsigned long long>(stats.mStolen),
        static_cast<unsigned long long>(stats.mWaited),
        static_cast<double>(stats.mWaitMicroseconds) / 1000.0,
        static_cast<unsigned long long>(sPoseJobs.mReaderTaken),
        static_cast<unsigned long long>(sPoseJobs.mGateTaken),
        static_cast<unsigned long long>(sPoseJobs.mCloseTaken),
        static_cast<unsigned long long>(stats.mWakeCalls),
        static_cast<unsigned long long>(stats.mOpens)
      );
    }
  }
} // namespace moho
