// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/core/UnitWeaponWeakPtrReflection.h"

#include <cstdint>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/SerializationError.h"
#include "scfa/core/utils/Global.h"
#include "moho/unit/core/UnitWeapon.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using WeakPtrUnitWeaponType = moho::RWeakPtrType<moho::UnitWeapon>;

  [[nodiscard]] WeakPtrUnitWeaponType* AcquireWeakPtrUnitWeaponType()
  {
    static WeakPtrUnitWeaponType sInstance;
    return &sInstance;
  }

  [[nodiscard]] scfa::RRef MakeUnitWeaponRef(
    moho::UnitWeapon* weapon
  )
  {
    scfa::RRef out{};
    out.mObj = nullptr;
    out.mType = scfa::CachedLookup<moho::UnitWeapon>(moho::UnitWeapon::sType);
    if (!weapon) {
      return out;
    }

    scfa::RType* dynamicType = scfa::CachedLookup<moho::UnitWeapon>(moho::UnitWeapon::sType);
    try {
      dynamicType = scfa::LookupRType(typeid(*weapon));
    } catch (...) {
      dynamicType = scfa::CachedLookup<moho::UnitWeapon>(moho::UnitWeapon::sType);
    }

    std::int32_t baseOffset = 0;
    const bool isDerived = dynamicType != nullptr &&
      scfa::CachedLookup<moho::UnitWeapon>(moho::UnitWeapon::sType) != nullptr &&
      dynamicType->IsDerivedFrom(scfa::CachedLookup<moho::UnitWeapon>(moho::UnitWeapon::sType), &baseOffset);

    out.mObj = isDerived ? scfa::CompleteObject(weapon, baseOffset) : static_cast<void*>(weapon);
    out.mType = dynamicType ? dynamicType : scfa::CachedLookup<moho::UnitWeapon>(moho::UnitWeapon::sType);
    return out;
  }

  [[nodiscard]] moho::UnitWeapon* ReadPointerUnitWeapon(
    scfa::ReadArchive* const archive,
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

    const scfa::RRef upcast =
      scfa::REF_UpcastPtr(source, scfa::CachedLookup<moho::UnitWeapon>(moho::UnitWeapon::sType));
    if (upcast.mObj) {
      return static_cast<moho::UnitWeapon*>(upcast.mObj);
    }

    const char* const expected = scfa::CachedLookup<moho::UnitWeapon>(moho::UnitWeapon::sType)
      ? scfa::CachedLookup<moho::UnitWeapon>(moho::UnitWeapon::sType)->GetName()
      : "UnitWeapon";
    const char* const actual = source.GetTypeName();
    const fa::string msg = scfa::STR_Printf(
      "Archive read failure: expected a pointer to some object of type \"%s\", but found an object of type \"%s\" "
      "instead",
      expected ? expected : "UnitWeapon",
      actual ? actual : "null"
    );
    throw scfa::SerializationError(msg.c_str());
  }

  struct UnitWeaponWeakPtrReflectionBootstrap
  {
    UnitWeaponWeakPtrReflectionBootstrap()
    {
      (void)moho::register_WeakPtr_UnitWeapon_Type();
    }
  };

  UnitWeaponWeakPtrReflectionBootstrap gUnitWeaponWeakPtrReflectionBootstrap;
} // namespace

namespace moho
{
  void WeakPtr_UnitWeapon::Deserialize(
    scfa::ReadArchive* const archive,
    void* const objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const weak = static_cast<WeakPtr<UnitWeapon>*>(objectPtr);
    if (!archive || !weak) {
      return;
    }

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    weak->ResetFromObject(ReadPointerUnitWeapon(archive, owner));
  }

  void WeakPtr_UnitWeapon::Serialize(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const weak = static_cast<WeakPtr<UnitWeapon>*>(objectPtr);
    if (!archive || !weak) {
      return;
    }

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    const scfa::RRef objectRef = MakeUnitWeaponRef(weak->GetObjectPtr());
    scfa::WriteRawPointer(archive, objectRef, scfa::TrackedPointerState::Unowned, owner);
  }

  const char* RWeakPtrType<UnitWeapon>::GetName() const
  {
    static const fa::string sName =
      scfa::STR_Printf("WeakPtr<%s>", scfa::CachedLookup<moho::UnitWeapon>(moho::UnitWeapon::sType)->GetName());
    return sName.c_str();
  }

  fa::string RWeakPtrType<UnitWeapon>::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    auto* const weak = static_cast<const WeakPtr<UnitWeapon>*>(ref.mObj);
    if (!weak || !weak->HasValue()) {
      return fa::string("NULL");
    }

    const scfa::RRef pointeeRef = MakeUnitWeaponRef(weak->GetObjectPtr());
    if (!pointeeRef.mObj) {
      return fa::string("NULL");
    }

    const fa::string inner = pointeeRef.GetLexical();
    return scfa::STR_Printf("[%s]", inner.c_str());
  }

  const scfa::RIndexed* RWeakPtrType<UnitWeapon>::IsIndexed() const
  {
    return this;
  }

  const scfa::RIndexed* RWeakPtrType<UnitWeapon>::IsPointer() const
  {
    return this;
  }

  void RWeakPtrType<UnitWeapon>::Init()
  {
    size_ = sizeof(WeakPtr<UnitWeapon>);
    version_ = 1;
    serLoadFunc_ = &WeakPtr_UnitWeapon::Deserialize;
    serSaveFunc_ = &WeakPtr_UnitWeapon::Serialize;
  }

  scfa::RRef RWeakPtrType<UnitWeapon>::SubscriptIndex(
    void* const obj,
    const int ind
  ) const
  {
    SCFA_ASSERT(ind == 0);

    auto* const weak = static_cast<WeakPtr<UnitWeapon>*>(obj);
    return MakeUnitWeaponRef(weak ? weak->GetObjectPtr() : nullptr);
  }

  size_t RWeakPtrType<UnitWeapon>::GetCount(
    void* const obj
  ) const
  {
    auto* const weak = static_cast<WeakPtr<UnitWeapon>*>(obj);
    return (weak && weak->HasValue()) ? 1u : 0u;
  }

  scfa::RType* register_WeakPtr_UnitWeapon_Type_00()
  {
    WeakPtrUnitWeaponType* const type = AcquireWeakPtrUnitWeaponType();
    scfa::PreRegisterRType(typeid(WeakPtr<UnitWeapon>), type);
    return type;
  }

  void register_WeakPtr_UnitWeapon_Type()
  {
    (void)register_WeakPtr_UnitWeapon_Type_00();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_WeakPtr_UnitWeapon_Type_00_c604f3,
  moho::register_WeakPtr_UnitWeapon_Type_00
)
