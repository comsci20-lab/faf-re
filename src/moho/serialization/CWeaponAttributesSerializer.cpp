// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/SerializationError.h"
#include "scfa/core/utils/Global.h"
#include "moho/sim/SimArchiveMode.h"
#include "moho/entity/EntityCategorySetVectorReflection.h"
#include "moho/resource/blueprints/RUnitBlueprint.h"
#include "moho/serialization/SBlackListInfoVectorReflection.h"
#include "moho/unit/core/CWeaponAttributes.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{

  [[nodiscard]] moho::RUnitBlueprintWeapon* ReadRUnitBlueprintWeaponPointer(
    scfa::ReadArchive* archive,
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

    const scfa::RRef upcast = scfa::REF_UpcastPtr(source, scfa::RTypeOf<moho::RUnitBlueprintWeapon>());
    if (upcast.mObj) {
      return static_cast<moho::RUnitBlueprintWeapon*>(upcast.mObj);
    }

    const char* const expected = scfa::RTypeOf<moho::RUnitBlueprintWeapon>()
      ? scfa::RTypeOf<moho::RUnitBlueprintWeapon>()->GetName()
      : "RUnitBlueprintWeapon";
    const char* const actual = source.GetTypeName();
    const fa::string msg = scfa::STR_Printf(
      "Archive read failure: expected a pointer to some object of type \"%s\", but found an object of type \"%s\" "
      "instead",
      expected ? expected : "RUnitBlueprintWeapon",
      actual ? actual : "null"
    );
    throw scfa::SerializationError(msg.c_str());
  }

  [[nodiscard]] scfa::RRef MakeRUnitBlueprintWeaponRef(
    moho::RUnitBlueprintWeapon* value
  )
  {
    scfa::RRef ref{};
    ref.mObj = value;
    ref.mType = scfa::RTypeOf<moho::RUnitBlueprintWeapon>();
    return ref;
  }

} // namespace

namespace moho
{
} // namespace moho

namespace
{
} // namespace

namespace moho
{
  void CWeaponAttributes::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (archive == nullptr || static_cast<const void*>(this) == nullptr) {
      return;
    }

    const scfa::RRef owner{};
    mBlueprint = ReadRUnitBlueprintWeaponPointer(archive, owner);
    archive->ReadFloat(&mFiringTolerance);
    archive->ReadFloat(&mRateOfFire);
    archive->ReadFloat(&mMinRadius);
    archive->ReadFloat(&mMaxRadius);
    archive->ReadFloat(&mMinRadiusSq);
    archive->ReadFloat(&mMaxRadiusSq);
    archive->ReadString(&mType);
    archive->ReadFloat(&mDamageRadius);
    archive->ReadFloat(&mDamage);
    archive->ReadFloat(&mUnusedSaveFloat0);
    archive->ReadFloat(&mUnusedSaveFloat1);
    if (moho::gSimExactArchive.load(std::memory_order_relaxed)) {
      archive->ReadFloat(&mMaxHeightDiff);
    }
  }

  /**
   * Saves the reflected pointer/string/float lanes for `CWeaponAttributes`.
   */
  void CWeaponAttributes::MemberSerialize(
    scfa::WriteArchive* const archive
  )
  {
    const scfa::RRef owner{};

    scfa::RRef blueprintRef = MakeRUnitBlueprintWeaponRef(mBlueprint);
    scfa::WriteRawPointer(archive, blueprintRef, scfa::TrackedPointerState::Unowned, owner);
    archive->WriteFloat(mFiringTolerance);
    archive->WriteFloat(mRateOfFire);
    archive->WriteFloat(mMinRadius);
    archive->WriteFloat(mMaxRadius);
    archive->WriteFloat(mMinRadiusSq);
    archive->WriteFloat(mMaxRadiusSq);
    archive->WriteString(const_cast<fa::string*>(&mType));
    archive->WriteFloat(mDamageRadius);
    archive->WriteFloat(mDamage);
    archive->WriteFloat(mUnusedSaveFloat0);
    archive->WriteFloat(mUnusedSaveFloat1);
    if (moho::gSimExactArchive.load(std::memory_order_relaxed)) {
      archive->WriteFloat(mMaxHeightDiff);
    }
  }
} // namespace moho

namespace moho
{
  struct CWeaponAttributesSerializer : scfa::SerSaveLoadHelper<CWeaponAttributes>
  {};
} // namespace moho

namespace
{
  moho::CWeaponAttributesSerializer gCWeaponAttributesSerializer;
} // namespace

namespace
{

  template <typename TObject>
  [[nodiscard]] scfa::RType* ResolveCachedArchiveType()
  {
    static scfa::RType* cached = nullptr;
    if (!cached) {
      cached = scfa::LookupRType(typeid(TObject));
    }
    return cached;
  }

  template <typename TObject>
  void ReadObjectByCachedType(
    scfa::ReadArchive* const archive,
    void* const objectPtr,
    scfa::RRef* const ownerRef
  )
  {
    if (archive == nullptr) {
      return;
    }

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    if (scfa::RType* const type = ResolveCachedArchiveType<TObject>()) {
      archive->Read(type, objectPtr, owner);
    }
  }

  template <typename TObject>
  void WriteObjectByCachedType(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    const scfa::RRef* const ownerRef
  )
  {
    if (archive == nullptr) {
      return;
    }

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    if (scfa::RType* const type = ResolveCachedArchiveType<TObject>()) {
      archive->Write(type, objectPtr, owner);
    }
  }

} // namespace
