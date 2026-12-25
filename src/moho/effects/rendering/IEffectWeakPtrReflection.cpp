// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/effects/rendering/IEffectWeakPtrReflection.h"

#include <cstdint>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/SerializationError.h"
#include "scfa/core/utils/Global.h"
#include "moho/effects/rendering/IEffect.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using WeakPtrIEffectType = moho::RWeakPtrType<moho::IEffect>;

  [[nodiscard]] WeakPtrIEffectType* AcquireWeakPtrIEffectType()
  {
    static WeakPtrIEffectType sInstance;
    return &sInstance;
  }

  [[nodiscard]] scfa::RRef MakeIEffectRef(
    moho::IEffect* effect
  )
  {
    scfa::RRef out{};
    out.mObj = nullptr;
    out.mType = moho::IEffect::StaticGetClass();
    if (!effect) {
      return out;
    }

    scfa::RType* dynamicType = moho::IEffect::StaticGetClass();
    try {
      dynamicType = scfa::LookupRType(typeid(*effect));
    } catch (...) {
      dynamicType = moho::IEffect::StaticGetClass();
    }

    std::int32_t baseOffset = 0;
    const bool isDerived = dynamicType != nullptr && moho::IEffect::StaticGetClass() != nullptr &&
      dynamicType->IsDerivedFrom(moho::IEffect::StaticGetClass(), &baseOffset);

    out.mObj = isDerived ? scfa::CompleteObject(effect, baseOffset) : static_cast<void*>(effect);
    out.mType = dynamicType ? dynamicType : moho::IEffect::StaticGetClass();
    return out;
  }

  [[nodiscard]] moho::IEffect* ReadPointerIEffect(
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

    const scfa::RRef upcast = scfa::REF_UpcastPtr(source, moho::IEffect::StaticGetClass());
    if (upcast.mObj) {
      return static_cast<moho::IEffect*>(upcast.mObj);
    }

    const char* const expected =
      moho::IEffect::StaticGetClass() ? moho::IEffect::StaticGetClass()->GetName() : "IEffect";
    const char* const actual = source.GetTypeName();
    const fa::string msg = scfa::STR_Printf(
      "Archive read failure: expected a pointer to some object of type \"%s\", but found an object of type \"%s\" "
      "instead",
      expected ? expected : "IEffect",
      actual ? actual : "null"
    );
    throw scfa::SerializationError(msg.c_str());
  }

  struct IEffectWeakPtrReflectionBootstrap
  {
    IEffectWeakPtrReflectionBootstrap()
    {
      (void)moho::register_WeakPtr_IEffect_Type();
    }
  };

  IEffectWeakPtrReflectionBootstrap gIEffectWeakPtrReflectionBootstrap;
} // namespace

namespace moho
{
  /**
   * Rebinds one `WeakPtr<IEffect>` node to a new owner link and updates the
   * intrusive owner chain in-place without allocating.
   */
  WeakPtr<IEffect>* RelinkWeakPtrIEffect(
    WeakPtr<IEffect>* const weak,
    IEffect* const effect
  ) noexcept
  {
    if (weak == nullptr) {
      return nullptr;
    }

    weak->ResetFromObject(effect);
    return weak;
  }

  void WeakPtr_IEffect::Deserialize(
    scfa::ReadArchive* const archive,
    void* const objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const weak = static_cast<WeakPtr<IEffect>*>(objectPtr);
    if (!archive || !weak) {
      return;
    }

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    (void)RelinkWeakPtrIEffect(weak, ReadPointerIEffect(archive, owner));
  }

  void WeakPtr_IEffect::Serialize(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const weak = static_cast<WeakPtr<IEffect>*>(objectPtr);
    if (!archive || !weak) {
      return;
    }

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    const scfa::RRef objectRef = MakeIEffectRef(weak->GetObjectPtr());
    scfa::WriteRawPointer(archive, objectRef, scfa::TrackedPointerState::Unowned, owner);
  }

  /**
   * Builds `WeakPtr<IEffect>` once and returns it.
   */
  const char* RWeakPtrType<IEffect>::GetName() const
  {
    static const fa::string sName = scfa::STR_Printf("WeakPtr<%s>", moho::IEffect::StaticGetClass()->GetName());
    return sName.c_str();
  }

  fa::string RWeakPtrType<IEffect>::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    auto* const weak = static_cast<const WeakPtr<IEffect>*>(ref.mObj);
    if (!weak || !weak->HasValue()) {
      return fa::string("NULL");
    }

    const scfa::RRef pointeeRef = MakeIEffectRef(weak->GetObjectPtr());
    if (!pointeeRef.mObj) {
      return fa::string("NULL");
    }

    const fa::string inner = pointeeRef.GetLexical();
    return scfa::STR_Printf("[%s]", inner.c_str());
  }

  const scfa::RIndexed* RWeakPtrType<IEffect>::IsIndexed() const
  {
    return this;
  }

  const scfa::RIndexed* RWeakPtrType<IEffect>::IsPointer() const
  {
    return this;
  }

  void RWeakPtrType<IEffect>::Init()
  {
    size_ = sizeof(WeakPtr<IEffect>);
    version_ = 1;
    serLoadFunc_ = &WeakPtr_IEffect::Deserialize;
    serSaveFunc_ = &WeakPtr_IEffect::Serialize;
  }

  scfa::RRef RWeakPtrType<IEffect>::SubscriptIndex(
    void* const obj,
    const int ind
  ) const
  {
    SCFA_ASSERT(ind == 0);

    auto* const weak = static_cast<WeakPtr<IEffect>*>(obj);
    return MakeIEffectRef(weak ? weak->GetObjectPtr() : nullptr);
  }

  size_t RWeakPtrType<IEffect>::GetCount(
    void* const obj
  ) const
  {
    auto* const weak = static_cast<WeakPtr<IEffect>*>(obj);
    return (weak && weak->HasValue()) ? 1u : 0u;
  }

  scfa::RType* register_WeakPtr_IEffect_Type_00()
  {
    WeakPtrIEffectType* const type = AcquireWeakPtrIEffectType();
    scfa::PreRegisterRType(typeid(WeakPtr<IEffect>), type);
    return type;
  }

  void register_WeakPtr_IEffect_Type()
  {
    (void)register_WeakPtr_IEffect_Type_00();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_WeakPtr_IEffect_Type_00_ad6e8d,
  moho::register_WeakPtr_IEffect_Type_00
)
