// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/core/UnitWeakPtrReflection.h"

#include <cstdint>
#include <stdexcept>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/utils/Global.h"
#include "moho/unit/core/Unit.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using WeakPtrUnitType = moho::RWeakPtrType<moho::Unit>;

  [[nodiscard]] WeakPtrUnitType* AcquireWeakPtrUnitType()
  {
    static WeakPtrUnitType sInstance;
    return &sInstance;
  }

  [[nodiscard]] scfa::RRef MakeUnitRef(
    moho::Unit* unit
  )
  {
    scfa::RRef out{};
    out.mObj = nullptr;
    out.mType = scfa::RTypeOf<moho::Unit>();
    if (!unit) {
      return out;
    }

    scfa::RType* dynamicType = scfa::RTypeOf<moho::Unit>();
    try {
      dynamicType = scfa::LookupRType(typeid(*unit));
    } catch (...) {
      dynamicType = scfa::RTypeOf<moho::Unit>();
    }

    std::int32_t baseOffset = 0;
    if (
      dynamicType && scfa::RTypeOf<moho::Unit>() && dynamicType->IsDerivedFrom(scfa::RTypeOf<moho::Unit>(), &baseOffset)
    ) {
      out.mObj = scfa::CompleteObject(unit, baseOffset);
      out.mType = dynamicType;
      return out;
    }

    out.mObj = unit;
    out.mType = dynamicType ? dynamicType : scfa::RTypeOf<moho::Unit>();
    return out;
  }

  [[nodiscard]] moho::Unit* ReadPointerUnit(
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

    const scfa::RRef upcast = scfa::REF_UpcastPtr(source, scfa::RTypeOf<moho::Unit>());
    if (upcast.mObj) {
      return static_cast<moho::Unit*>(upcast.mObj);
    }

    const char* const expected = scfa::RTypeOf<moho::Unit>() ? scfa::RTypeOf<moho::Unit>()->GetName() : "Unit";
    const char* const actual = source.GetTypeName();
    const fa::string message = scfa::STR_Printf(
      "Archive read failure: expected a pointer to some object of type \"%s\", but found an object of type \"%s\" "
      "instead",
      expected ? expected : "Unit",
      actual ? actual : "null"
    );
    throw std::runtime_error(message.c_str());
  }

  struct UnitWeakPtrReflectionBootstrap
  {
    UnitWeakPtrReflectionBootstrap()
    {
      (void)moho::register_WeakPtr_Unit_Type();
    }
  };

  UnitWeakPtrReflectionBootstrap gUnitWeakPtrReflectionBootstrap;
} // namespace

namespace moho
{
  void WeakPtr_Unit::Deserialize(
    scfa::ReadArchive* const archive,
    void* const objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const weak = static_cast<WeakPtr<Unit>*>(objectPtr);
    if (!archive || !weak) {
      return;
    }

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    weak->Set(ReadPointerUnit(archive, owner));
  }

  void WeakPtr_Unit::Serialize(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const weak = static_cast<WeakPtr<Unit>*>(objectPtr);
    if (!archive || !weak) {
      return;
    }

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    scfa::WriteRawPointer(archive, MakeUnitRef(weak->GetObjectPtr()), scfa::TrackedPointerState::Unowned, owner);
  }

  const char* RWeakPtrType<Unit>::GetName() const
  {
    static const fa::string sName = scfa::STR_Printf("WeakPtr<%s>", scfa::RTypeOf<moho::Unit>()->GetName());
    return sName.c_str();
  }

  fa::string RWeakPtrType<Unit>::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    auto* const weak = static_cast<const WeakPtr<Unit>*>(ref.mObj);
    if (!weak || !weak->HasValue()) {
      return fa::string("NULL");
    }

    const scfa::RRef pointeeRef = MakeUnitRef(weak->GetObjectPtr());
    if (!pointeeRef.mObj) {
      return fa::string("NULL");
    }

    const fa::string inner = pointeeRef.GetLexical();
    return scfa::STR_Printf("[%s]", inner.c_str());
  }

  const scfa::RIndexed* RWeakPtrType<Unit>::IsIndexed() const
  {
    return this;
  }

  const scfa::RIndexed* RWeakPtrType<Unit>::IsPointer() const
  {
    return this;
  }

  void RWeakPtrType<Unit>::Init()
  {
    size_ = sizeof(WeakPtr<Unit>);
    version_ = 1;
    serLoadFunc_ = &WeakPtr_Unit::Deserialize;
    serSaveFunc_ = &WeakPtr_Unit::Serialize;
  }

  scfa::RRef RWeakPtrType<Unit>::SubscriptIndex(
    void* const obj,
    const int ind
  ) const
  {
    SCFA_ASSERT(ind == 0);
    auto* const weak = static_cast<WeakPtr<Unit>*>(obj);
    return MakeUnitRef(weak ? weak->GetObjectPtr() : nullptr);
  }

  size_t RWeakPtrType<Unit>::GetCount(
    void* const obj
  ) const
  {
    auto* const weak = static_cast<WeakPtr<Unit>*>(obj);
    return (weak && weak->HasValue()) ? 1u : 0u;
  }

  /**
   * Constructs/preregisters RTTI for `WeakPtr<Unit>`.
   */
  scfa::RType* register_WeakPtr_Unit_Type_00()
  {
    WeakPtrUnitType* const type = AcquireWeakPtrUnitType();
    scfa::PreRegisterRType(typeid(WeakPtr<Unit>), type);
    return type;
  }

  /**
   * Registers `WeakPtr<Unit>` reflection.
   */
  void register_WeakPtr_Unit_Type()
  {
    (void)register_WeakPtr_Unit_Type_00();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_WeakPtr_Unit_Type_00_6d7fb4,
  moho::register_WeakPtr_Unit_Type_00
)
