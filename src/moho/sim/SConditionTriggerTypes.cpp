// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/SConditionTriggerTypes.h"

#include <cstdint>
#include <cstring>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "moho/resource/blueprints/RBlueprint.h"
#include "moho/sim/CArmyStats.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{

  scfa::RType* gETriggerOperatorType = nullptr;
  scfa::RType* gSConditionCategorySetType = nullptr;
  scfa::RType* gFastVectorSConditionType = nullptr;

  void DestroySTriggerState(
    moho::STrigger* const trigger
  )
  {
    if (!trigger) {
      return;
    }

    // Destroys every live condition (`_Destroy_range`), releases a heap block
    // the way the vector allocated it and rebinds the inline window, then the
    // name.
    trigger->mConditions.ResetStorageToInline();
    trigger->mName.tidy(true, 0U);
  }

} // namespace

namespace moho
{
  scfa::RType* SCondition::sType = nullptr;
  scfa::RType* STrigger::sType = nullptr;

  scfa::RType* SCondition::StaticGetClass()
  {
    return scfa::CachedLookup<SCondition>(sType);
  }

  scfa::RType* STrigger::StaticGetClass()
  {
    return scfa::CachedLookup<STrigger>(sType);
  }

  void SCondition::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    scfa::TrackedPointerInfo& tracked = scfa::ReadRawPointer(archive, scfa::RRef{});
    if (!tracked.object) {
      mItem = nullptr;
    } else {
      scfa::RRef sourceRef{};
      sourceRef.mObj = tracked.object;
      sourceRef.mType = tracked.type ? tracked.type : CArmyStatItem::StaticGetClass();
      const scfa::RRef upcastRef = scfa::REF_UpcastPtr(sourceRef, CArmyStatItem::StaticGetClass());
      mItem = static_cast<CArmyStatItem*>(upcastRef.mObj ? upcastRef.mObj : tracked.object);
    }

    archive->Read(scfa::CachedLookup<ETriggerOperator>(gETriggerOperatorType), &mOp, scfa::RRef{});
    archive->Read(
      scfa::CachedLookup<BVSet<const RBlueprint*, EntityCategoryHelper>>(gSConditionCategorySetType),
      &mCat,
      scfa::RRef{}
    );
    archive->ReadFloat(&mVal);
  }

  void SCondition::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    scfa::RRef itemRef{};
    itemRef.mObj = mItem;
    itemRef.mType = CArmyStatItem::StaticGetClass();
    scfa::WriteRawPointer(archive, itemRef, scfa::TrackedPointerState::Unowned, scfa::RRef{});

    archive->Write(scfa::CachedLookup<ETriggerOperator>(gETriggerOperatorType), &mOp, scfa::RRef{});
    archive->Write(
      scfa::CachedLookup<BVSet<const RBlueprint*, EntityCategoryHelper>>(gSConditionCategorySetType),
      &mCat,
      scfa::RRef{}
    );
    archive->WriteFloat(mVal);
  }

  STrigger::STrigger()
    : mName()
    , mConditions()
  {
    // the empty name and the condition vector armed on its two inline slots,
    // which is `fastvector_n<SCondition, 2>`'s own constructor.
  }

  STrigger::~STrigger()
  {
    DestroySTriggerState(this);
  }

  void STrigger::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    archive->ReadString(&mName);
    archive->Read(
      scfa::CachedLookup<scfa::fastvector<SCondition>>(gFastVectorSConditionType), &mConditions, scfa::RRef{}
    );
  }

  void STrigger::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    archive->WriteString(const_cast<fa::string*>(&mName));
    archive->Write(
      scfa::CachedLookup<scfa::fastvector<SCondition>>(gFastVectorSConditionType), &mConditions, scfa::RRef{}
    );
  }
} // namespace moho

namespace moho
{
  struct SConditionSerializer : scfa::SerSaveLoadHelper<SCondition>
  {};
} // namespace moho

namespace
{
  moho::SConditionSerializer gSConditionSerializer;
} // namespace

namespace moho
{
  struct STriggerSerializer : scfa::SerSaveLoadHelper<STrigger>
  {};
} // namespace moho

namespace
{
  moho::STriggerSerializer gSTriggerSerializer;
} // namespace
