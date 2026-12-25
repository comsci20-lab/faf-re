// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/utils/Global.h"
#include "moho/ai/CAiAttackerImpl.h"
#include "moho/ai/CAiTarget.h"
#include "moho/ai/EAiAttackerEvent.h"
#include "moho/ai/IAiAttacker.h"
#include "moho/task/CTaskThread.h"
#include "moho/unit/core/Unit.h"
#include "moho/unit/core/UnitWeapon.h"
#include "moho/unit/tasks/CAcquireTargetTask.h"
#include "legacy/containers/Vector.h"

using namespace moho;

namespace
{
  using WeaponPointerVector = fa::vector<moho::UnitWeapon*>;
  using AcquireTargetTaskPointerVector = fa::vector<moho::CAcquireTargetTask*>;

} // namespace

/**
 * Loads owned `UnitWeapon*` and `CAcquireTargetTask*` pointer vectors from the
 * archive and rewrites vector lanes to match serialized counts.
 */
void CAiAttackerImpl::DeserializePointerVectors(
  scfa::ReadArchive* const archive,
  CAiAttackerImpl* const object
)
{
  if (!archive || !object) {
    return;
  }

  unsigned int weaponCount = 0;
  archive->ReadCount(&weaponCount);
  object->mWeapons.assign(static_cast<std::size_t>(weaponCount), nullptr);

  for (unsigned int i = 0; i < weaponCount; ++i) {
    scfa::RRef ownerRef{};
    archive->ReadPointerOwned(&object->mWeapons[static_cast<std::size_t>(i)], &ownerRef);
  }

  unsigned int taskCount = 0;
  archive->ReadCount(&taskCount);
  object->mTasks.assign(static_cast<std::size_t>(taskCount), nullptr);

  for (unsigned int i = 0; i < taskCount; ++i) {
    scfa::RRef ownerRef{};
    archive->ReadPointerOwned(&object->mTasks[static_cast<std::size_t>(i)], &ownerRef);
  }
}

/**
 * Saves owned `UnitWeapon*` and `CAcquireTargetTask*` pointer vectors using
 * tracked-pointer ownership mode.
 */
void CAiAttackerImpl::SerializePointerVectors(
  scfa::WriteArchive* const archive,
  const CAiAttackerImpl* const object
)
{
  if (!archive || !object) {
    return;
  }

  const scfa::RRef ownerRef{};

  const unsigned int weaponCount = static_cast<unsigned int>(object->mWeapons.size());
  archive->WriteUInt(weaponCount);
  for (unsigned int i = 0; i < weaponCount; ++i) {
    archive->WritePointer<moho::UnitWeapon>(
      object->mWeapons[static_cast<std::size_t>(i)], scfa::TrackedPointerState::Owned, ownerRef
    );
  }

  const unsigned int taskCount = static_cast<unsigned int>(object->mTasks.size());
  archive->WriteUInt(taskCount);
  for (unsigned int i = 0; i < taskCount; ++i) {
    archive->WritePointer<moho::CAcquireTargetTask>(
      object->mTasks[static_cast<std::size_t>(i)], scfa::TrackedPointerState::Owned, ownerRef
    );
  }
}

/**
 * Restores attacker base/interface payload plus serialized member lanes in the
 * original read order.
 */
void CAiAttackerImpl::MemberDeserialize(
  scfa::ReadArchive* const archive
)
{
  if (!archive) {
    return;
  }

  scfa::RType* const attackerType = scfa::RTypeOf<moho::IAiAttacker>();
  scfa::RType* const stageType = scfa::RTypeOf<moho::CTaskStage>();
  scfa::RType* const threadType = scfa::RTypeOf<moho::WeakPtr<moho::CTaskThread>>();
  scfa::RType* const targetType = scfa::RTypeOf<moho::CAiTarget>();
  scfa::RType* const reportingType = scfa::RTypeOf<moho::EAiAttackerEvent>();

  SCFA_ASSERT(attackerType != nullptr);
  SCFA_ASSERT(stageType != nullptr);
  SCFA_ASSERT(threadType != nullptr);
  SCFA_ASSERT(targetType != nullptr);
  SCFA_ASSERT(reportingType != nullptr);
  if (!attackerType || !stageType || !threadType || !targetType || !reportingType) {
    return;
  }

  const scfa::RRef trackedStageRef(&mStage, stageType);
  (void)archive->TrackPointer(trackedStageRef);

  scfa::RRef ownerRef{};
  archive->Read(attackerType, static_cast<IAiAttacker*>(this), ownerRef);

  ownerRef = scfa::RRef{};
  archive->ReadPointer(&mUnit, &ownerRef);

  DeserializePointerVectors(archive, this);

  ownerRef = scfa::RRef{};
  archive->Read(stageType, &mStage, ownerRef);

  ownerRef = scfa::RRef{};
  archive->Read(threadType, &mThread, ownerRef);

  ownerRef = scfa::RRef{};
  archive->Read(targetType, &mDesiredTarget, ownerRef);

  ownerRef = scfa::RRef{};
  archive->Read(reportingType, &mReportingState, ownerRef);
}

/**
 * Serializes attacker base/interface payload plus serialized member lanes in
 * the original write order.
 */
void CAiAttackerImpl::MemberSerialize(
  scfa::WriteArchive* const archive
) const
{
  if (!archive) {
    return;
  }

  auto* const mutableObject = const_cast<CAiAttackerImpl*>(this);
  scfa::RType* const attackerType = scfa::RTypeOf<moho::IAiAttacker>();
  scfa::RType* const stageType = scfa::RTypeOf<moho::CTaskStage>();
  scfa::RType* const threadType = scfa::RTypeOf<moho::WeakPtr<moho::CTaskThread>>();
  scfa::RType* const targetType = scfa::RTypeOf<moho::CAiTarget>();
  scfa::RType* const reportingType = scfa::RTypeOf<moho::EAiAttackerEvent>();

  SCFA_ASSERT(attackerType != nullptr);
  SCFA_ASSERT(stageType != nullptr);
  SCFA_ASSERT(threadType != nullptr);
  SCFA_ASSERT(targetType != nullptr);
  SCFA_ASSERT(reportingType != nullptr);
  if (!attackerType || !stageType || !threadType || !targetType || !reportingType) {
    return;
  }

  const scfa::RRef trackedStageRef(&mutableObject->mStage, stageType);
  (void)archive->PreCreatedPtr(trackedStageRef);

  scfa::RRef ownerRef{};
  archive->Write(attackerType, static_cast<const IAiAttacker*>(this), ownerRef);

  archive->WritePointer<moho::Unit>(mUnit, scfa::TrackedPointerState::Unowned, ownerRef);

  SerializePointerVectors(archive, this);

  ownerRef = scfa::RRef{};
  archive->Write(stageType, &mStage, ownerRef);

  ownerRef = scfa::RRef{};
  archive->Write(threadType, &mThread, ownerRef);

  ownerRef = scfa::RRef{};
  archive->Write(targetType, &mDesiredTarget, ownerRef);

  ownerRef = scfa::RRef{};
  archive->Write(reportingType, &mReportingState, ownerRef);
}

// `CAiAttackerImplSerializer:: Deserialize`/`Serialize` below already call
// `CAiAttackerImpl:: MemberDeserialize`/`MemberSerialize` directly.

namespace moho
{
  struct CAiAttackerImplSerializer : scfa::SerSaveLoadHelper<CAiAttackerImpl>
  {};
} // namespace moho

namespace
{
  moho::CAiAttackerImplSerializer gCAiAttackerImplSerializer;
} // namespace
