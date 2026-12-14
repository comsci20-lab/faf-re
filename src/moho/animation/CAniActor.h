// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include "moho/core/PartSlab.h"
#include "platform/PlatformDefines.h"
#include <cstddef>
#include <cstdint>

#include <memory>
#include "gpg/core/reflection/Reflection.h"
#include "gpg/core/utils/SharedPtrUtils.h"
#include "moho/containers/TDatList.h"
#include "moho/render/camera/VTransform.h"

namespace gpg
{
  class SerConstructResult;
} // namespace gpg

namespace LuaPlus
{
  class LuaStackObject;
} // namespace LuaPlus

namespace moho
{
  class CAniActor;

  /**
   * Engine addition: without a client (headless, unless `--keep-client-data` is given) the units'
   * sync blocks and the armies' recon records hold no mesh and pose handles: only a client reads
   * them. Poses then stay unique and are reused in place (`sim_RecyclePose`).
   */
  void POSE_SetKeepClientHandles(bool keep) noexcept;
  /**
   * Whether `actor`'s poses are held for a client. Those of 11 bones always are, as each update
   * has to take a new block from `SimBlockLane`, which decides the block the next formation gets.
   */
  [[nodiscard]] bool POSE_HoldClientHandles(const CAniActor& actor) noexcept;
  /** The mesh handles of the recon records, which no sim code reads. */
  [[nodiscard]] bool POSE_KeepClientHandles() noexcept;

  class CAniPose;
  class CAniSkel;
  class IAniManipulator;
  class VTransform;

  /**
   * Engine addition, headless `--bone-stats` (dedicated-server plan WP8): when set,
   * `UpdateManipulators` calls it once per actor update with `manipulatorClass == nullptr` and
   * `boneIndex == -1` (a fresh pose), then once for every bone whose local transform a
   * manipulator's update changed, with that manipulator's RTTI class name. Null in the game.
   */
  using AniBoneWriteHook = void (*)(const CAniPose* pose, const char* manipulatorClass, int boneIndex);
  extern AniBoneWriteHook gAniBoneWriteHook;

  /**
   * Engine addition, server mode (plan WP8.1, #118): when set, `UpdateManipulators` calls it once per actor update,
   * after its manipulators ran, on whichever thread ran the update (a pose job's worker or the sim thread), while the
   * pose's bones are still in that thread's cache. It may only read the actor and its pose. Null in the game.
   */
  using AniPoseUpdatedHook = void (*)(const CAniActor& actor);
  extern AniPoseUpdatedHook gAniPoseUpdatedHook;

#if SCFA_ARCH_64BIT
  /**
   * Engine addition (sim_PoseSleep): what the steady tests read of the actor's unit besides the world transform:
   * the aim manipulator's dead / stunned / being-built bits, the animation manipulator's orientations and velocity,
   * the thrust manipulator's transform, force and yaw torque, the builder arm's aim target and on-target state. No
   * wake follows their changes, so a pose-asleep actor compares them.
   */
  struct SPoseSleepInputs
  {
    VTransform mTransform{};       // GetTransform(), which is mVarDat.mCurTransform
    Wm3::Quatf mLastOrient{};      // mVarDat.mLastTransform.orient_
    Wm3::Vec3f mVelocity{};        // GetVelocity()
    Wm3::Vector3f mMotionForce{};  // UnitMotion->mForce
    float mMotionYawTorque = 0.0f; // UnitMotion->mTorque.y
    Wm3::Vector3f mBuilderAim{};   // AiBuilder->BuilderGetAimTarget()
    std::uint8_t mUnitBits = 0u;   // POSE_SleepUnitBits
    bool mBuilderOnTarget = false; // AiBuilder->BuilderGetOnTarget()
  };
#endif

  class CAniActor
  {
  public:
    // Engine addition (sim_UnitParts, 64-bit): a unit's first actor sits in the block behind the unit
    // (moho/core/PartSlab.h).
    SCFA_PART_SLAB_ALLOCATED

    CAniActor() = default;

    /**
     * Address: 0x0063A8F0 (FUN_0063A8F0, ??0CAniActor@Moho@@QAE@ABV?$shared_ptr@VCAniPose@Moho@@@boost@@0@Z)
     *
     * What it does:
     * Copies both pose handles (current pose first: the binary takes it in ECX
     * and stores it at +0x00) and self-links the manipulator list head.
     */
    CAniActor(const std::shared_ptr<CAniPose>& pose, const std::shared_ptr<CAniPose>& priorPose);

    /**
     * Address: 0x0063A930 (FUN_0063A930, ??1CAniActor@Moho@@QAE@XZ)
     *
     * What it does:
     * Deletes all linked manipulators, unlinks the actor list head, and
     * releases pose shared-pointer ownership lanes.
     */
    ~CAniActor();

    /**
     * Address: 0x0063B030 (FUN_0063B030, Moho::CAniActor::MemberConstruct)
     *
     * What it does:
     * Allocates one `CAniActor` and publishes it as an unowned serialization
     * construct result.
     */
    static void
    MemberConstruct(gpg::ReadArchive& archive, int version, const gpg::RRef& ownerRef, gpg::SerConstructResult& result);

    /**
     * Address: 0x0063E200 (FUN_0063E200, sub_63E200)
     *
     * What it does:
     * Loads pose pointers and owned manipulator chain from archive payload.
     */
    void MemberDeserialize(gpg::ReadArchive* archive);

    /**
     * Address: 0x0063E2A0 (FUN_0063E2A0, sub_63E2A0)
     *
     * What it does:
     * Saves pose pointers and owned manipulator chain to archive payload.
     */
    void MemberSerialize(gpg::WriteArchive* archive) const;

    /**
     * Address: 0x005E3CF0 (FUN_005E3CF0,
     * ?GetSkeleton@CAniActor@Moho@@QBE?AV?$shared_ptr@$$CBVCAniSkel@Moho@@@boost@@XZ)
     *
     * What it does:
     * Returns the current skeleton handle from the actor-owned pose object.
     */
    [[nodiscard]]
    std::shared_ptr<const CAniSkel> GetSkeleton() const;

    /**
     * Address: 0x005BDD50 (FUN_005BDD50, ?GetPoseShared@CAniActor@Moho@@QBE?AV?$shared_ptr@VCAniPose@Moho@@@boost@@XZ)
     *
     * What it does:
     * Returns one retained shared-ptr handle to this actor's current pose.
     */
    [[nodiscard]]
    std::shared_ptr<CAniPose> GetPoseShared() const;

    /**
     * Address: 0x005BDD70 (FUN_005BDD70,
     * ?GetPriorPoseShared@CAniActor@Moho@@QBE?AV?$shared_ptr@VCAniPose@Moho@@@boost@@XZ)
     *
     * What it does:
     * Returns one retained shared-ptr handle to this actor's prior pose.
     */
    [[nodiscard]]
    std::shared_ptr<CAniPose> GetPriorPoseShared() const;

    /**
     * Address: 0x0063AA20 (FUN_0063AA20)
     *
     * What it does:
     * Replaces both pose handles; `Unit::SetPoses` calls it.
     */
    void AssignPoses(const std::shared_ptr<CAniPose>& pose, const std::shared_ptr<CAniPose>& priorPose) noexcept;

    /**
     * Address: 0x0063AA80 (FUN_0063AA80, ?UpdateManipulators@CAniActor@Moho@@QAEXABVVTransform@2@@Z)
     *
     * IDA signature:
     * void __thiscall Moho::CAniActor::UpdateManipulators(Moho::CAniActor *this, struct Moho::VTransform *a2);
     *
     * What it does:
     * Advances this actor one animation step: retires the current pose into
     * `mPriorPose`, installs a fresh copy of it as `mPose`, rebuilds that copy's
     * bone transforms under `worldTransform`, then runs every enabled
     * manipulator in precedence order.
     */
    void UpdateManipulators(const VTransform& worldTransform);

    /// Engine addition (sim_ParallelPose): true when `test` holds for every enabled manipulator.
    [[nodiscard]] bool AllEnabledManipulators(bool (*test)(const IAniManipulator& manipulator)) const;

    /**
     * Engine addition (`sim_PoseLoadEarly`): asks for the memory the manipulator update reads, a step at a time, so
     * it arrives while the unit moves. Stage 0: the actor; 1: its pose and first manipulator; 2: the next ones. Only
     * prefetches: nothing is read that the actor does not own.
     */
    void LoadForUpdate(int stage) const noexcept;

    /**
     * Address: 0x0063AD40 (FUN_0063AD40, Moho::CAniActor::ResolveBoneIndex)
     *
     * What it does:
     * Resolves one Lua bone selector (index/name/nil) into a validated bone
     * index for this actor's current skeleton.
     */
    [[nodiscard]] int ResolveBoneIndex(LuaPlus::LuaStackObject& boneArg);

    /**
     * Address: 0x0063AB50 (FUN_0063AB50, Moho::CAniActor::EnableBoneIndex)
     *
     * What it does:
     * Enables/disables all manipulator watch-bone bindings that target one
     * exact bone index.
     */
    void EnableBoneIndex(bool enabled, int index);

    /**
     * Address: 0x0063ABC0 (FUN_0063ABC0, Moho::CAniActor::EnableBoneString)
     *
     * What it does:
     * Enables/disables the first wildcard-matching watch-bone binding per
     * manipulator.
     */
    void EnableBoneString(const char* boneName, bool enabled);

    /**
     * Address: 0x0063AC00 (FUN_0063AC00, Moho::CAniActor::KillManipulatorByBoneIndex)
     *
     * What it does:
     * Deletes each manipulator whose watch-bone list contains `index`.
     */
    void KillManipulatorByBoneIndex(int index);

    /**
     * Address: 0x0063AC50 (FUN_0063AC50, Moho::CAniActor::KillManipulatorsByBonePattern)
     *
     * What it does:
     * Deletes each manipulator that has at least one watch bone whose skeleton
     * name wildcard-matches `bonePattern`.
     */
    void KillManipulatorsByBonePattern(const char* bonePattern);

    /**
     * Address: 0x0063ACA0 (FUN_0063ACA0, Moho::CAniActor::KillManipulator)
     *
     * What it does:
     * Deletes the exact manipulator instance when that object is linked in this
     * actor's precedence list.
     */
    void KillManipulator(IAniManipulator* manipulator);

  public:
    static gpg::RType* sType;

    std::shared_ptr<CAniPose> mPose;                           // +0x00
    std::shared_ptr<CAniPose> mPriorPose;                      // +0x08
    TDatList<IAniManipulator, void> mManipulatorsByPrecedence; // +0x10
#if SCFA_ARCH_64BIT
    /// Engine addition: `mPose` has the binary lane's bone count. Kept so that asking does not read the pose, which a
    /// worker has just written; every assignment of `mPose` is followed by RememberPoseLane.
    bool mPoseInBinaryLane = false;
    /// Engine addition (sim_PoseSteadySkip): `mPriorPose` holds the same pose as `mPose` (bones, flags, world
    /// transform, scale), as the last full update left them.
    bool mPriorPoseMatches = false;
    /// Engine addition (sim_PoseSteadySkip): how many enabled manipulators the last full update ran.
    std::uint8_t mPoseRunCount = 0u;
    /// Engine addition (sim_PoseSteadySkip): full (not skipped) pose updates so far; each manipulator the last one
    /// ran holds it in `IAniManipulator::mPoseRunStamp`.
    std::uint32_t mFullPoseUpdates = 0u;
    /// Engine addition (sim_PoseSteadySkip): `CAniPose::EditCount` of `mPose` and `mPriorPose` when the last full
    /// update ended.
    std::uint32_t mPoseEditStamp = 0u;
    std::uint32_t mPriorPoseEditStamp = 0u;
    /// Engine addition (sim_PoseEditWatch): 0 while neither pose was written since the last full update began to
    /// watch them (`mPoseWatched`); any counted write of either sets it.
    std::uint8_t mPoseEdited = 1u;
    /// Engine addition (sim_PoseEditWatch): both poses' `mEditWatch` point at `mPoseEdited`.
    bool mPoseWatched = false;
    /// Engine addition (sim_PoseEditWatch): `mPose`'s world transform when the watch began.
    VTransform mSteadyWorld{};
    /// Engine addition (sim_PoseSleep): the last update was skipped as steady and nothing that could end that has
    /// happened since (POSE_WakeActor clears it); what the steady tests read of the unit when it fell asleep.
    bool mPoseAsleep = false;
    SPoseSleepInputs mPoseSleepInputs{};
    static constexpr std::uint8_t kPoseRunCountOverflow = 0xFFu;
#endif
    /// Engine addition (sim_PoseEditWatch): watch both poses (when no other actor watches either); drop the watch.
    void WatchPoses() noexcept;
    void UnwatchPoses() noexcept;
    void RememberPoseLane() noexcept;
#if SCFA_ARCH_64BIT
    /// Engine addition (sim_PoseSleepCheck): the update under `worldTransform` would be skipped as steady.
    [[nodiscard]] bool WouldSkipAsSteady(
      const VTransform& worldTransform
    ) const
    {
      return mPriorPoseMatches && IsSteadyPoseStep(worldTransform);
    }
    /// Engine addition (sim_PoseSleepCheck): why the update would not be skipped (for the check log).
    [[nodiscard]] const char* WhyNotSteady(const VTransform& worldTransform) const;
#endif

  private:
#if SCFA_ARCH_64BIT
    /// Engine addition (sim_PoseSteadySkip): this update would give the pose of the last one (see the definition).
    [[nodiscard]] bool IsSteadyPoseStep(const VTransform& worldTransform) const;
#endif
  };

#if SCFA_ARCH_64BIT
  extern bool sim_PoseSleep;
  extern bool sim_PoseSleepCheck;

  /// Engine addition (sim_PoseSleep): something that a pose-asleep actor's steady test reads may have changed (a
  /// manipulator made, destroyed, enabled or disabled, any script call on a manipulator, the weapon's target): its
  /// next update runs in full. Waking an actor that is awake does nothing.
  inline void POSE_WakeActor(
    CAniActor* const actor
  ) noexcept
  {
    if (actor != nullptr) {
      actor->mPoseAsleep = false;
    }
  }

  /// The dead / stunned / being-built bits a pose-asleep actor compares (the aim manipulator's steady test reads them).
  [[nodiscard]] inline std::uint8_t POSE_SleepUnitBits(
    const bool dead,
    const bool stunned,
    const bool beingBuilt
  ) noexcept
  {
    return static_cast<std::uint8_t>((dead ? 1u : 0u) | (stunned ? 2u : 0u) | (beingBuilt ? 4u : 0u));
  }
#endif

  /**
   * Demangled: gpg::SerSaveLoadHelper<class Moho::CAniActor>
   *
   * Per-instantiation addresses (one compiler-emitted body per `T`; see the
   * template's class-level comment in Reflection.h for the general shape):
   *  - ctor / compiler dynamic-initializer (`register_CAniActorSerializer`):
   *    0x00BD2B60 (__xc_a-reachable; dead zero-xref COMDAT duplicate:
   *    0x0063C1E0)
   *  - dtor: 0x00BFAD00 (no recovered mangled name; body confirmed via raw
   *    asm to just call `ResetLinks()`, same as every other instantiation's
   *    real destructor)
   *  - Init(): 0x0063C210
   *  - Deserialize(): 0x0063B0A0
   *  - Serialize(): 0x0063B0C0
   */
  struct CAniActorSerializer : gpg::SerSaveLoadHelper<CAniActor>
  {};

  class CAniActorTypeInfo : public gpg::RType
  {
  public:
    /**
     * Address: 0x0063A770 (FUN_0063A770, ??0CAniActorTypeInfo@Moho@@QAE@@Z)
     *
     * What it does:
     * Preregisters `CAniActor` RTTI ownership for lazy type lookup.
     */
    CAniActorTypeInfo();

    /**
     * Address: 0x0063A800 (FUN_0063A800, Moho::CAniActorTypeInfo::dtr)
     *
     * VFTable SLOT: 2
     */
    ~CAniActorTypeInfo() override;

    /**
     * Address: 0x0063A7F0 (FUN_0063A7F0, Moho::CAniActorTypeInfo::GetName)
     *
     * VFTable SLOT: 3
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Address: 0x0063A7D0 (FUN_0063A7D0, Moho::CAniActorTypeInfo::Init)
     *
     * VFTable SLOT: 9
     */
    void Init() override;
  };

  /**
   * Address: 0x00BD2B00 (FUN_00BD2B00, register_CAniActorTypeInfo)
   *
   * What it does:
   * Constructs the static `CAniActorTypeInfo` object.
   */
  void register_CAniActorTypeInfo();

  /**
   * Address: 0x00BD2B60 (FUN_00BD2B60, register_CAniActorSerializer)
   *
   * What it does:
   * Forces this translation unit's global `CAniActorSerializer` instance to
   * link into the reflection bootstrap sequence. The ctor/vtable-install/
   * atexit-dtor-registration sequence this address decompiles to is MSVC's
   * own compiler-generated dynamic initializer for that global, not
   * hand-written source -- see `gpg::SerSaveLoadHelper<T>` in Reflection.h.
   */
  void register_CAniActorSerializer();

  SCFA_LAYOUT_ASSERT(offsetof(CAniActor, mPose) == 0x00, "CAniActor::mPose offset must be 0x00");
  SCFA_LAYOUT_ASSERT(offsetof(CAniActor, mPriorPose) == 0x08, "CAniActor::mPriorPose offset must be 0x08");
  SCFA_LAYOUT_ASSERT(
    offsetof(CAniActor, mManipulatorsByPrecedence) == 0x10,
    "CAniActor::mManipulatorsByPrecedence offset must be 0x10"
  );
  SCFA_LAYOUT_ASSERT(sizeof(CAniActor) == 0x18, "CAniActor size must be 0x18");
  SCFA_LAYOUT_ASSERT(sizeof(CAniActorTypeInfo) == 0x64, "CAniActorTypeInfo size must be 0x64");
} // namespace moho
