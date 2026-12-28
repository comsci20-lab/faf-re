// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CFireWeaponTask.h"

#include <cmath>
#include <cstdlib>
#include <new>
#include <string>
#include <stdexcept>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/utils/Global.h"
#include "moho/ai/CAiSiloBuildImpl.h"
#include "moho/misc/StatItem.h"
#include "moho/resource/blueprints/RUnitBlueprint.h"
#include "moho/script/CScriptObject.h"
#include "moho/unit/core/CWeaponAttributes.h"
#include "moho/unit/core/UnitWeapon.h"
#include "moho/unit/core/Unit.h"

using namespace moho;

namespace moho
{
  class CFireWeaponTaskTypeInfo;
  void register_CFireWeaponTaskTypeInfo();
} // namespace moho

namespace
{
  constexpr std::int32_t kHoldFireState = 1;

  /**
   * x87 `fld`/`fistp` conversion under the default control word: round to nearest-even, and the integer-indefinite
   * value 0x80000000 for NaN or any value outside the int32 range (+inf included).
   */
  [[nodiscard]] std::int32_t RoundToFireClockTicks(
    const float ticks
  ) noexcept
  {
    constexpr float kInt32Bound = 2147483648.0f;
    if (!(ticks >= -kInt32Bound && ticks < kInt32Bound)) {
      return static_cast<std::int32_t>(0x80000000u);
    }
    return static_cast<std::int32_t>(std::nearbyint(ticks));
  }

  template <class T>
  scfa::RRef MakeTrackedRef(
    T* object
  )
  {
    scfa::RRef out{};
    out.mObj = nullptr;
    out.mType = scfa::RTypeOf<T>();
    if (!object) {
      return out;
    }

    scfa::RType* dynamicType = out.mType;
    try {
      dynamicType = scfa::LookupRType(typeid(*object));
    } catch (...) {
      dynamicType = out.mType;
    }

    std::int32_t baseOffset = 0;
    const bool derived = dynamicType->IsDerivedFrom(out.mType, &baseOffset);
    SCFA_ASSERT(derived);
    if (!derived) {
      out.mObj = object;
      out.mType = dynamicType;
      return out;
    }

    out.mObj = scfa::CompleteObject(object, baseOffset);
    out.mType = dynamicType;
    return out;
  }

  template <class T>
  T* ReadTrackedPointer(
    scfa::ReadArchive* archive,
    const scfa::RType* expectedType,
    const scfa::RRef& ownerRef
  )
  {
    const scfa::TrackedPointerInfo& tracked = scfa::ReadRawPointer(archive, ownerRef);
    if (!tracked.object) {
      return nullptr;
    }

    scfa::RRef source{};
    source.mObj = tracked.object;
    source.mType = tracked.type;
    if (scfa::RRef upcast = scfa::REF_UpcastPtr(source, expectedType); upcast.mObj) {
      return static_cast<T*>(upcast.mObj);
    }

    const char* const expected = expectedType ? expectedType->GetName() : "null";
    const char* const actual = source.GetTypeName();
    const fa::string msg = scfa::STR_Printf(
      "Archive read failure: expected a pointer to some object of type \"%s\", but found an object of type \"%s\" "
      "instead",
      expected ? expected : "null",
      actual ? actual : "null"
    );
    throw std::runtime_error(msg.c_str());
  }

  [[nodiscard]] bool WeaponHasTarget(
    const UnitWeapon* const weapon
  ) noexcept
  {
    return weapon != nullptr && weapon->mTarget.targetType != EAiTargetType::AITARGET_None;
  }

  [[nodiscard]] bool WeaponCanAttackTarget(
    UnitWeapon* const weapon
  ) noexcept
  {
    if (weapon == nullptr || !WeaponHasTarget(weapon)) {
      return false;
    }

    return UnitWeapon::CanAttackTarget(&weapon->mTarget, weapon);
  }

  [[nodiscard]] bool WeaponCheckSilo(
    const UnitWeapon* const weapon
  ) noexcept
  {
    if (!weapon) {
      return true;
    }

    return const_cast<UnitWeapon*>(weapon)->CheckSilo();
  }

  [[nodiscard]] bool WeaponTargetIsTooClose(
    UnitWeapon* const weapon
  ) noexcept
  {
    if (!weapon) {
      return false;
    }

    return weapon->TargetIsTooClose(&weapon->mTarget) != ESolutionStatus::TRS_Available;
  }

  template <class T>
  void WriteTrackedPointer(
    scfa::WriteArchive* archive,
    T* pointer,
    scfa::TrackedPointerState state,
    const scfa::RRef& owner
  )
  {
    const scfa::RRef objectRef = MakeTrackedRef(pointer);
    scfa::WriteRawPointer(archive, objectRef, state, owner);
  }
} // namespace

namespace moho
{
  /**
   * Initializes a reflected fire-task object with null unit/weapon lanes.
   */
  CFireWeaponTask::CFireWeaponTask()
    : CTask(nullptr, false)
  {
    mUnit = nullptr;
    mWeapon = nullptr;
    mFireClock = 0;
  }

  /**
   * Binds this task to a unit weapon, captures its owning unit, and resets the
   * fire clock.
   */
  CFireWeaponTask::CFireWeaponTask(
    UnitWeapon* const weapon
  )
    : CTask(nullptr, false)
  {
    mUnit = weapon ? weapon->mUnit : nullptr;
    mFireClock = 0;
    mWeapon = weapon;
  }

  /**
   * Base teardown only: `InstanceCounter<CFireWeaponTask>`'s -1, then `CTask`.
   */
  CFireWeaponTask::~CFireWeaponTask() {}

  /**
   * Services weapon-fire cooldown, checks target/weapon gates, and triggers a
   * weapon fire when the task is ready.
   */
  int CFireWeaponTask::Execute()
  {
    if (mFireClock != 0) {
      mFireClock = static_cast<std::int32_t>(static_cast<std::uint32_t>(mFireClock) - 1u);
    }

    UnitWeapon* const weapon = mWeapon;
#if SCFA_ARCH_64BIT
    // Added in our engine implementation (task_WalkAheadNested): what the tests below read of the weapon, and of its
    // target when the next step tests it.
    if (weapon != nullptr && task_WalkAheadNested) {
      const Entity* const target = mFireClock <= 1 && weapon->mTarget.targetType == EAiTargetType::AITARGET_Entity
        ? weapon->mTarget.targetEntity.GetObjectPtr()
        : nullptr;
      const void* const notes[] = {
        &weapon->mEnabled,
        &weapon->mTarget.targetEntity,
        &weapon->mWeaponBlueprint,
        target,
        target != nullptr ? &target->mVarDat.mIsDead : nullptr,
      };
      TaskWalkNote(notes);
    }
#endif
    if (!weapon || weapon->mEnabled == 0u) {
      return mFireClock != 0 ? 1 : -2;
    }

    if (weapon->mWeaponBlueprint && weapon->mWeaponBlueprint->ManualFire != 0u) {
      return mFireClock != 0 ? 1 : -2;
    }

    Unit* const unit = mUnit;
    if (!unit) {
      return 1;
    }

    // The first gate is `CAiTarget::HasTarget` -- a live unit, blip or ground
    // target -- not a bare target-type test.
    if (mFireClock == 0 && unit->mUnitVarDat.mFireState != kHoldFireState && weapon->mTarget.HasTarget()) {
      // `CanFire && CheckSilo && !TargetIsTooClose`. The `CanFire` term was
      // missing here, and for every non-winged unit that call reduces to
      // `weapon->mCanFire` -- the flag CAimManipulator raises once the turret has
      // actually reached its aim point. Without it the gun fires the moment it has
      // a target, while the turret is still slewing, so the shot leaves along
      // whatever direction the muzzle happens to be pointing rather than at the
      // ordered position.
      if (
        WeaponCanAttackTarget(weapon) && UnitWeapon::CanFire(weapon, &weapon->mTarget) && WeaponCheckSilo(weapon) &&
        !WeaponTargetIsTooClose(weapon)
      ) {
        const bool canAttackGround =
          weapon->mWeaponBlueprint == nullptr || weapon->mWeaponBlueprint->CannotAttackGround == 0u;
        if (canAttackGround || weapon->mTarget.targetType != EAiTargetType::AITARGET_Ground) {
          weapon->Fire();

          float rateOfFire = weapon->mAttributes.mRateOfFire;
          if (rateOfFire < 0.0f) {
            rateOfFire = weapon->mAttributes.mBlueprint->RateOfFire;
          }

          // `divss 10.0, rof` then `fld`/`fistp` with no zero guard, so the
          // clock is rounded to nearest, not truncated. A `RateOfFire = 0`
          // weapon (the unlabeled target-acquisition dummy in slot 0 of every
          // T3 strategic bomber) gets fistp(+inf) = 0x80000000: it fires once
          // and its clock never counts back to zero. Skipping the store for rof
          // <= 0 re-fired that dummy every tick, pushing the desired-target
          // owner's mShotsAtTarget past AttackGroundTries and letting
          // CAcquireTargetTask report AAS_OverShotCount, which ends the attack
          // order before the Bomb weapon (slot 1) gets its run.
          mFireClock = RoundToFireClockTicks(10.0f / rateOfFire);
        }
      }
    }

    return 1;
  }

  /**
   * Loads the reflected base task, weapon pointer, unit pointer, and fire clock
   * from archive storage.
   */
  void CFireWeaponTask::MemberDeserialize(
    scfa::ReadArchive* const archive,
    int /*version*/,
    const scfa::RRef& ownerRef
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    archive->Read(scfa::RTypeOf<CTask>(), this, ownerRef);
    mWeapon = ReadTrackedPointer<UnitWeapon>(archive, scfa::RTypeOf<UnitWeapon>(), ownerRef);
    mUnit = ReadTrackedPointer<Unit>(archive, scfa::RTypeOf<Unit>(), ownerRef);
    archive->ReadInt(&mFireClock);
  }

  /**
   * Saves the reflected base task, weapon pointer, unit pointer, and fire clock
   * into archive storage.
   */
  void CFireWeaponTask::MemberSerialize(
    scfa::WriteArchive* const archive,
    int /*version*/,
    const scfa::RRef& ownerRef
  ) const
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    archive->Write(scfa::RTypeOf<CTask>(), this, ownerRef);
    WriteTrackedPointer(archive, mWeapon, scfa::TrackedPointerState::Unowned, ownerRef);
    WriteTrackedPointer(archive, mUnit, scfa::TrackedPointerState::Unowned, ownerRef);
    archive->WriteInt(mFireClock);
  }
} // namespace moho

namespace
{
  struct FireWeaponTaskReflectionBootstrap
  {
    FireWeaponTaskReflectionBootstrap()
    {
      // moho::CFireWeaponTaskSerializer registers itself via its own plain
      // global's dynamic initializer (see CFireWeaponTaskSerializer.cpp);
      // this bootstrap only needs to force the TypeInfo provider.
      (void)moho::register_CFireWeaponTaskTypeInfo();
    }
  };

  FireWeaponTaskReflectionBootstrap gFireWeaponTaskReflectionBootstrap;
} // namespace

namespace moho
{
  struct CFireWeaponTaskSerializer : scfa::SerSaveLoadHelper<CFireWeaponTask>
  {};
} // namespace moho

namespace
{
  moho::CFireWeaponTaskSerializer gCFireWeaponTaskSerializer;
} // namespace
