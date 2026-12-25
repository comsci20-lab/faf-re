// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/core/UnitFastVectorReflection.h"

#include <cstdint>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/FastVector.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/SerializationError.h"
#include "scfa/core/utils/Global.h"
#include "moho/entity/Entity.h"
#include "moho/sim/ReconBlip.h"
#include "moho/unit/core/Unit.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using WeakPtrEntityFastVectorType = scfa::RFastVectorType<moho::WeakPtr<moho::Entity>>;
  using ReconBlipPtrFastVectorType = scfa::RFastVectorType<moho::ReconBlip*>;

  [[nodiscard]] WeakPtrEntityFastVectorType* AcquireWeakPtrEntityFastVectorType()
  {
    static WeakPtrEntityFastVectorType sInstance;
    return &sInstance;
  }

  [[nodiscard]] ReconBlipPtrFastVectorType* AcquireReconBlipPtrFastVectorType()
  {
    static ReconBlipPtrFastVectorType sInstance;
    return &sInstance;
  }

  [[nodiscard]] scfa::RType* CachedReconBlipType()
  {
    static scfa::RType* cached = nullptr;
    if (!cached) {
      cached = moho::ReconBlip::sType;
      if (!cached) {
        cached = scfa::LookupRType(typeid(moho::ReconBlip));
        moho::ReconBlip::sType = cached;
      }
    }
    return cached;
  }

  [[nodiscard]] scfa::RType* CachedReconBlipPointerType()
  {
    static scfa::RType* cached = nullptr;
    if (!cached) {
      cached = scfa::LookupRType(typeid(moho::ReconBlip*));
    }
    return cached;
  }

  [[nodiscard]] scfa::RRef MakeWeakPtrEntityRef(
    moho::WeakPtr<moho::Entity>* value
  )
  {
    scfa::RRef out{};
    out.mObj = value;
    out.mType = scfa::RTypeOf<moho::WeakPtr<moho::Entity>>();
    return out;
  }

  [[nodiscard]] scfa::RRef MakeReconBlipObjectRef(
    moho::ReconBlip* blip
  )
  {
    scfa::RRef out{};
    out.mObj = nullptr;
    out.mType = CachedReconBlipType();
    if (!blip) {
      return out;
    }

    scfa::RType* dynamicType = CachedReconBlipType();
    try {
      dynamicType = scfa::LookupRType(typeid(*blip));
    } catch (...) {
      dynamicType = CachedReconBlipType();
    }

    std::int32_t baseOffset = 0;
    const bool isDerived = dynamicType != nullptr && CachedReconBlipType() != nullptr &&
      dynamicType->IsDerivedFrom(CachedReconBlipType(), &baseOffset);

    out.mObj = isDerived ? scfa::CompleteObject(blip, baseOffset) : static_cast<void*>(blip);
    out.mType = dynamicType ? dynamicType : CachedReconBlipType();
    return out;
  }

  [[nodiscard]] scfa::RRef MakeReconBlipPointerSlotRef(
    moho::ReconBlip** slot
  )
  {
    if (scfa::RType* const pointerType = CachedReconBlipPointerType(); pointerType != nullptr) {
      scfa::RRef out{};
      out.mObj = slot;
      out.mType = pointerType;
      return out;
    }

    return MakeReconBlipObjectRef(slot ? *slot : nullptr);
  }

  [[nodiscard]] moho::ReconBlip* ReadPointerReconBlip(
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

    const scfa::RRef upcast = scfa::REF_UpcastPtr(source, CachedReconBlipType());
    if (upcast.mObj) {
      return static_cast<moho::ReconBlip*>(upcast.mObj);
    }

    const char* const expected = CachedReconBlipType() ? CachedReconBlipType()->GetName() : "ReconBlip";
    const char* const actual = source.GetTypeName();
    const fa::string message = scfa::STR_Printf(
      "Archive read failure: expected a pointer to some object of type \"%s\", but found an object of type \"%s\" "
      "instead",
      expected ? expected : "ReconBlip",
      actual ? actual : "null"
    );
    throw scfa::SerializationError(message.c_str());
  }

  /**
   * Deserializes `fastvector<WeakPtr<Entity>>` count/lane payloads.
   */
  void LoadFastVectorWeakPtrEntity(
    scfa::ReadArchive* const archive,
    void* const objectPtr,
    int,
    scfa::RRef* const ownerRef
  )
  {
    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::WeakPtr<moho::Entity>>*>(objectPtr);

    unsigned int count = 0;
    archive->ReadCount(&count);
    vec.resize(count, moho::WeakPtr<moho::Entity>{});
    for (unsigned int i = 0; i < count; ++i) {
      archive->Read(scfa::RTypeOf<moho::WeakPtr<moho::Entity>>(), &vec[i], *ownerRef);
    }
  }

  /**
   * Serializes `fastvector<WeakPtr<Entity>>` count/lane payloads.
   */
  void SaveFastVectorWeakPtrEntity(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    int,
    scfa::RRef* const ownerRef
  )
  {
    const auto& vec = *static_cast<const scfa::fastvector<moho::WeakPtr<moho::Entity>>*>(objectPtr);

    const unsigned int count = static_cast<unsigned int>(vec.size());
    archive->WriteUInt(count);
    for (unsigned int i = 0; i < count; ++i) {
      archive->Write(scfa::RTypeOf<moho::WeakPtr<moho::Entity>>(), &vec[i], *ownerRef);
    }
  }

  /**
   * Deserializes `fastvector<ReconBlip*>` count and tracked-pointer lanes.
   */
  void LoadFastVectorReconBlipPointer(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    if (!archive || objectPtr == 0) {
      return;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::ReconBlip*>*>(objectPtr);

    unsigned int count = 0;
    archive->ReadCount(&count);

    moho::ReconBlip* fill = nullptr;
    vec.resize(count, fill);

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      vec[i] = ReadPointerReconBlip(archive, owner);
    }
  }

  /**
   * Serializes `fastvector<ReconBlip*>` count and tracked-pointer lanes.
   */
  void SaveFastVectorReconBlipPointer(
    scfa::WriteArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    if (!archive || objectPtr == 0) {
      return;
    }

    const auto& vec = *static_cast<const scfa::fastvector<moho::ReconBlip*>*>(objectPtr);

    const unsigned int count = static_cast<unsigned int>(vec.size());
    archive->WriteUInt(count);

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      const scfa::RRef objectRef = MakeReconBlipObjectRef(vec[i]);
      scfa::WriteRawPointer(archive, objectRef, scfa::TrackedPointerState::Unowned, owner);
    }
  }

  struct UnitFastVectorReflectionBootstrap
  {
    UnitFastVectorReflectionBootstrap()
    {
      (void)moho::register_FastVectorWeakPtrEntityType();
      (void)moho::register_FastVectorReconBlipPtrType();
    }
  };

  UnitFastVectorReflectionBootstrap gUnitFastVectorReflectionBootstrap;
} // namespace

namespace scfa
{
  RFastVectorType<moho::WeakPtr<moho::Entity>>::~RFastVectorType() = default;

  const char* RFastVectorType<moho::WeakPtr<moho::Entity>>::GetName() const
  {
    static const fa::string sName =
      scfa::STR_Printf("fastvector<%s>", scfa::RTypeOf<moho::WeakPtr<moho::Entity>>()->GetName());
    return sName.c_str();
  }

  fa::string RFastVectorType<moho::WeakPtr<moho::Entity>>::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    const fa::string base = scfa::RType::GetLexical(ref);
    return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
  }

  const scfa::RIndexed* RFastVectorType<moho::WeakPtr<moho::Entity>>::IsIndexed() const
  {
    return this;
  }

  void RFastVectorType<moho::WeakPtr<moho::Entity>>::Init()
  {
    size_ = sizeof(scfa::core::FastVectorInline<moho::WeakPtr<moho::Entity>>);
    version_ = 1;
    serLoadFunc_ = &LoadFastVectorWeakPtrEntity;
    serSaveFunc_ = &SaveFastVectorWeakPtrEntity;
  }

  scfa::RRef RFastVectorType<moho::WeakPtr<moho::Entity>>::SubscriptIndex(
    void* obj,
    const int ind
  ) const
  {
    if (!obj) {
      return MakeWeakPtrEntityRef(nullptr);
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::WeakPtr<moho::Entity>>*>(obj);
    SCFA_ASSERT(ind >= 0);
    SCFA_ASSERT(static_cast<std::size_t>(ind) < GetCount(obj));
    if (ind < 0 || static_cast<std::size_t>(ind) >= GetCount(obj) || vec.Data() == nullptr) {
      return MakeWeakPtrEntityRef(nullptr);
    }

    return MakeWeakPtrEntityRef(vec.Data() + ind);
  }

  size_t RFastVectorType<moho::WeakPtr<moho::Entity>>::GetCount(
    void* obj
  ) const
  {
    if (!obj) {
      return 0u;
    }

    const auto& vec = *static_cast<const scfa::fastvector<moho::WeakPtr<moho::Entity>>*>(obj);
    return vec.size();
  }

  void RFastVectorType<moho::WeakPtr<moho::Entity>>::SetCount(
    void* const obj,
    const int count
  ) const
  {
    static_cast<scfa::core::FastVectorInline<moho::WeakPtr<moho::Entity>>*>(obj)->resize(
      static_cast<std::size_t>(count), moho::WeakPtr<moho::Entity>{}
    );
  }

  RFastVectorType<moho::ReconBlip*>::~RFastVectorType() = default;

  const char* RFastVectorType<moho::ReconBlip*>::GetName() const
  {
    static const fa::string sName = scfa::STR_Printf("fastvector<%s>", moho::ReconBlip::GetPointerType()->GetName());
    return sName.c_str();
  }

  fa::string RFastVectorType<moho::ReconBlip*>::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    const fa::string base = scfa::RType::GetLexical(ref);
    return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
  }

  const scfa::RIndexed* RFastVectorType<moho::ReconBlip*>::IsIndexed() const
  {
    return this;
  }

  void RFastVectorType<moho::ReconBlip*>::Init()
  {
    size_ = sizeof(scfa::core::FastVectorInline<moho::ReconBlip*>);
    version_ = 1;
    serLoadFunc_ = &LoadFastVectorReconBlipPointer;
    serSaveFunc_ = &SaveFastVectorReconBlipPointer;
  }

  scfa::RRef RFastVectorType<moho::ReconBlip*>::SubscriptIndex(
    void* obj,
    const int ind
  ) const
  {
    if (!obj) {
      return MakeReconBlipPointerSlotRef(nullptr);
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::ReconBlip*>*>(obj);
    SCFA_ASSERT(ind >= 0);
    SCFA_ASSERT(static_cast<std::size_t>(ind) < GetCount(obj));
    if (vec.Data() == nullptr || ind < 0 || static_cast<std::size_t>(ind) >= GetCount(obj)) {
      return MakeReconBlipPointerSlotRef(nullptr);
    }

    return MakeReconBlipPointerSlotRef(vec.Data() + ind);
  }

  size_t RFastVectorType<moho::ReconBlip*>::GetCount(
    void* obj
  ) const
  {
    if (!obj) {
      return 0u;
    }

    const auto& vec = *static_cast<const scfa::fastvector<moho::ReconBlip*>*>(obj);
    return vec.size();
  }

  void RFastVectorType<moho::ReconBlip*>::SetCount(
    void* obj,
    const int count
  ) const
  {
    SCFA_ASSERT(obj != nullptr);
    SCFA_ASSERT(count >= 0);
    if (!obj || count < 0) {
      return;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::ReconBlip*>*>(obj);
    moho::ReconBlip* fill = nullptr;
    vec.resize(static_cast<std::size_t>(count), fill);
  }
} // namespace scfa

namespace moho
{
  /**
   * Constructs/preregisters RTTI for `fastvector<WeakPtr<Entity>>`.
   */
  scfa::RType* register_FastVectorWeakPtrEntityType_00()
  {
    WeakPtrEntityFastVectorType* const type = AcquireWeakPtrEntityFastVectorType();
    scfa::PreRegisterRType(typeid(scfa::fastvector<WeakPtr<Entity>>), type);
    return type;
  }

  /**
   * Registers `fastvector<WeakPtr<Entity>>` reflection.
   */
  void register_FastVectorWeakPtrEntityType()
  {
    (void)register_FastVectorWeakPtrEntityType_00();
  }

  /**
   * Constructs/preregisters RTTI for `fastvector<ReconBlip*>`.
   */
  scfa::RType* register_FastVectorReconBlipPtrType_00()
  {
    ReconBlipPtrFastVectorType* const type = AcquireReconBlipPtrFastVectorType();
    scfa::PreRegisterRType(typeid(scfa::fastvector<ReconBlip*>), type);
    return type;
  }

  /**
   * Registers `fastvector<ReconBlip*>` reflection.
   */
  void register_FastVectorReconBlipPtrType()
  {
    (void)register_FastVectorReconBlipPtrType_00();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_FastVectorWeakPtrEntityType_00_2ebb12,
  moho::register_FastVectorWeakPtrEntityType_00
)
SCFA_PREREGISTER_INIT(
  register_FastVectorReconBlipPtrType_00_2ebb12,
  moho::register_FastVectorReconBlipPtrType_00
)
