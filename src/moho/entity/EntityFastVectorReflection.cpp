// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/entity/EntityFastVectorReflection.h"

#include <cstdint>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/SerializationError.h"
#include "scfa/core/utils/Global.h"
#include "moho/entity/Entity.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using WeakPtrEntityType = moho::RWeakPtrType<moho::Entity>;
  using WeakPtrEntity = moho::WeakPtr<moho::Entity>;
  using EntityPtrVectorType = scfa::RVectorType<moho::Entity*>;
  using EntityPtrVector = fa::vector<moho::Entity*>;
  using EntityPtrFastVectorType = scfa::RFastVectorType<moho::Entity*>;

  [[nodiscard]] WeakPtrEntityType* AcquireWeakPtrEntityType()
  {
    static WeakPtrEntityType sInstance;
    return &sInstance;
  }

  [[nodiscard]] EntityPtrVectorType* AcquireEntityPtrVectorType()
  {
    static EntityPtrVectorType sInstance;
    return &sInstance;
  }

  [[nodiscard]] EntityPtrFastVectorType* AcquireEntityPtrFastVectorType()
  {
    static EntityPtrFastVectorType sInstance;
    return &sInstance;
  }

  [[nodiscard]] scfa::RType* CachedEntityPointerType()
  {
    static scfa::RType* cached = nullptr;
    if (!cached) {
      cached = scfa::LookupRType(typeid(moho::Entity*));
    }
    return cached;
  }

  [[nodiscard]] scfa::RRef MakeEntityObjectRef(
    moho::Entity* entity
  )
  {
    scfa::RRef out{};
    out.mType = scfa::RTypeOf<moho::Entity>();
    out.mObj = entity;
    if (!entity) {
      return out;
    }

    scfa::RType* dynamicType = scfa::RTypeOf<moho::Entity>();
    try {
      dynamicType = scfa::LookupRType(typeid(*entity));
    } catch (...) {
      dynamicType = scfa::RTypeOf<moho::Entity>();
    }

    int baseOffset = 0;
    if (
      dynamicType && scfa::RTypeOf<moho::Entity>() &&
      dynamicType->IsDerivedFrom(scfa::RTypeOf<moho::Entity>(), &baseOffset)
    ) {
      out.mObj = scfa::CompleteObject(entity, baseOffset);
      out.mType = dynamicType;
      return out;
    }

    out.mType = dynamicType ? dynamicType : scfa::RTypeOf<moho::Entity>();
    return out;
  }

  [[nodiscard]] scfa::RRef MakeEntityPointerSlotRef(
    moho::Entity** slot
  )
  {
    if (scfa::RType* const pointerType = CachedEntityPointerType(); pointerType != nullptr) {
      scfa::RRef out{};
      out.mObj = slot;
      out.mType = pointerType;
      return out;
    }

    return MakeEntityObjectRef(slot ? *slot : nullptr);
  }

  [[nodiscard]] moho::Entity* ReadEntityPointer(
    scfa::ReadArchive* archive,
    const scfa::RRef& ownerRef
  )
  {
    const scfa::TrackedPointerInfo tracked = scfa::ReadRawPointer(archive, ownerRef);
    if (!tracked.object) {
      return nullptr;
    }

    scfa::RRef source{};
    source.mObj = tracked.object;
    source.mType = tracked.type;

    const scfa::RRef upcast = scfa::REF_UpcastPtr(source, scfa::RTypeOf<moho::Entity>());
    if (upcast.mObj) {
      return static_cast<moho::Entity*>(upcast.mObj);
    }

    const char* const expected = scfa::RTypeOf<moho::Entity>() ? scfa::RTypeOf<moho::Entity>()->GetName() : "Entity";
    const char* const actual = source.GetTypeName();
    const fa::string message = scfa::STR_Printf(
      "Archive read failure: expected a pointer to some object of type \"%s\", but found an object of type \"%s\" "
      "instead",
      expected ? expected : "Entity",
      actual ? actual : "null"
    );
    throw scfa::SerializationError(message.c_str());
  }

  void LoadWeakPtrEntity(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const weak = static_cast<WeakPtrEntity*>(objectPtr);
    if (!archive || !weak) {
      return;
    }

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    weak->ResetFromObject(ReadEntityPointer(archive, owner));
  }

  void SaveWeakPtrEntity(
    scfa::WriteArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const weak = static_cast<WeakPtrEntity*>(objectPtr);
    if (!archive || !weak) {
      return;
    }

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    scfa::WriteRawPointer(
      archive, MakeEntityObjectRef(weak->GetObjectPtr()), scfa::TrackedPointerState::Unowned, owner
    );
  }

  void LoadEntityPointerVector(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const storage = static_cast<EntityPtrVector*>(objectPtr);
    if (!archive || !storage) {
      return;
    }

    unsigned int count = 0;
    archive->ReadCount(&count);

    EntityPtrVector loaded{};
    const std::size_t targetCount = static_cast<std::size_t>(count);
    if (targetCount > 0u) {
      loaded.reserve(targetCount);
      loaded.resize(targetCount, nullptr);
    }

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      loaded[static_cast<std::size_t>(i)] = ReadEntityPointer(archive, owner);
    }

    *storage = loaded;
  }

  void SaveEntityPointerVector(
    scfa::WriteArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const storage = static_cast<const EntityPtrVector*>(objectPtr);
    if (!archive || !storage) {
      return;
    }

    const unsigned int count = static_cast<unsigned int>(storage->size());
    archive->WriteUInt(count);

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      scfa::WriteRawPointer(
        archive, MakeEntityObjectRef((*storage)[static_cast<std::size_t>(i)]), scfa::TrackedPointerState::Unowned, owner
      );
    }
  }

  /**
   * Deserializes tracked `Entity*` pointer lanes into `fastvector<Entity*>` storage.
   */
  void LoadFastVectorEntityPointer(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    if (!archive || objectPtr == 0) {
      return;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::Entity*>*>(objectPtr);

    unsigned int count = 0;
    archive->ReadCount(&count);

    moho::Entity* fill = nullptr;
    vec.resize(count, fill);

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      const scfa::TrackedPointerInfo tracked = scfa::ReadRawPointer(archive, owner);
      if (!tracked.object) {
        vec[i] = nullptr;
        continue;
      }

      scfa::RRef source{};
      source.mObj = tracked.object;
      source.mType = tracked.type;

      const scfa::RRef upcast = scfa::REF_UpcastPtr(source, scfa::RTypeOf<moho::Entity>());
      if (upcast.mObj) {
        vec[i] = static_cast<moho::Entity*>(upcast.mObj);
        continue;
      }

      const char* const expected = scfa::RTypeOf<moho::Entity>() ? scfa::RTypeOf<moho::Entity>()->GetName() : "Entity";
      const char* const actual = source.GetTypeName();
      const fa::string message = scfa::STR_Printf(
        "Archive read failure: expected a pointer to some object of type \"%s\", but found an object of type \"%s\" "
        "instead",
        expected ? expected : "Entity",
        actual ? actual : "null"
      );
      throw scfa::SerializationError(message.c_str());
    }
  }

  /**
   * Serializes tracked `Entity*` pointer lanes from `fastvector<Entity*>` storage.
   */
  void SaveFastVectorEntityPointer(
    scfa::WriteArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    if (!archive || objectPtr == 0) {
      return;
    }

    const auto& vec = *static_cast<const scfa::fastvector<moho::Entity*>*>(objectPtr);

    const unsigned int count = static_cast<unsigned int>(vec.size());
    archive->WriteUInt(count);

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      const scfa::RRef objectRef = MakeEntityObjectRef(vec[i]);
      scfa::WriteRawPointer(archive, objectRef, scfa::TrackedPointerState::Unowned, owner);
    }
  }

  /**
   * Resizes one `fastvector<Entity*>` runtime lane and fills appended slots
   * with the caller-provided item pointer.
   */
  void ResizeFastVectorEntityPointers(
    const unsigned int newSize,
    moho::Entity* const* fillItem,
    scfa::core::FastVectorInline<moho::Entity*>& vec
  )
  {
    moho::Entity* const fill = fillItem ? *fillItem : nullptr;
    vec.resize(newSize, fill);
  }

  struct EntityFastVectorReflectionBootstrap
  {
    EntityFastVectorReflectionBootstrap()
    {
      (void)moho::register_WeakPtr_Entity_Type();
      (void)moho::register_VectorEntityPtr_Type();
      (void)moho::register_FastVectorEntityPtrType();
    }
  };

  [[maybe_unused]] EntityFastVectorReflectionBootstrap gEntityFastVectorReflectionBootstrap;
} // namespace

namespace moho
{
  void WeakPtr_Entity::Deserialize(
    scfa::ReadArchive* const archive,
    void* const objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    LoadWeakPtrEntity(archive, objectPtr, 0, ownerRef);
  }

  void WeakPtr_Entity::Serialize(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    SaveWeakPtrEntity(archive, objectPtr, 0, ownerRef);
  }

  /**
   * Builds `WeakPtr<Entity>` once and returns it.
   */
  const char* RWeakPtrType<Entity>::GetName() const
  {
    static const fa::string sName = scfa::STR_Printf("WeakPtr<%s>", scfa::RTypeOf<moho::Entity>()->GetName());
    return sName.c_str();
  }

  fa::string RWeakPtrType<Entity>::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    auto* const weak = static_cast<const WeakPtrEntity*>(ref.mObj);
    if (!weak || !weak->HasValue()) {
      return fa::string("NULL");
    }

    const scfa::RRef pointeeRef = MakeEntityObjectRef(weak->GetObjectPtr());
    if (!pointeeRef.mObj) {
      return fa::string("NULL");
    }

    const fa::string inner = pointeeRef.GetLexical();
    return scfa::STR_Printf("[%s]", inner.c_str());
  }

  const scfa::RIndexed* RWeakPtrType<Entity>::IsIndexed() const
  {
    return this;
  }

  const scfa::RIndexed* RWeakPtrType<Entity>::IsPointer() const
  {
    return this;
  }

  void RWeakPtrType<Entity>::Init()
  {
    size_ = sizeof(WeakPtrEntity);
    version_ = 1;
    serLoadFunc_ = &WeakPtr_Entity::Deserialize;
    serSaveFunc_ = &WeakPtr_Entity::Serialize;
  }

  scfa::RRef RWeakPtrType<Entity>::SubscriptIndex(
    void* obj,
    const int ind
  ) const
  {
    SCFA_ASSERT(ind == 0);

    auto* const weak = static_cast<WeakPtrEntity*>(obj);
    return MakeEntityObjectRef(weak ? weak->GetObjectPtr() : nullptr);
  }

  size_t RWeakPtrType<Entity>::GetCount(
    void* obj
  ) const
  {
    auto* const weak = static_cast<WeakPtrEntity*>(obj);
    return (weak && weak->HasValue()) ? 1u : 0u;
  }

  /**
   * Constructs and preregisters RTTI for `WeakPtr<Entity>`.
   */
  scfa::RType* register_WeakPtr_Entity_Type_00()
  {
    WeakPtrEntityType* const type = AcquireWeakPtrEntityType();
    scfa::PreRegisterRType(typeid(WeakPtrEntity), type);
    return type;
  }

  /**
   * Registers `WeakPtr<Entity>` reflection.
   */
  void register_WeakPtr_Entity_Type()
  {
    (void)register_WeakPtr_Entity_Type_00();
  }
} // namespace moho

namespace scfa
{
  RVectorType<moho::Entity*>::~RVectorType() = default;

  /**
   * Builds `vector<Entity *>` once from the `Entity*` pointer type and
   * returns it.
   */
  const char* RVectorType<moho::Entity*>::GetName() const
  {
    static const fa::string sName = scfa::STR_Printf("vector<%s>", moho::Entity::GetPointerType()->GetName());
    return sName.c_str();
  }

  fa::string RVectorType<moho::Entity*>::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    const fa::string base = scfa::RType::GetLexical(ref);
    return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
  }

  const scfa::RIndexed* RVectorType<moho::Entity*>::IsIndexed() const
  {
    return this;
  }

  void RVectorType<moho::Entity*>::Init()
  {
    size_ = sizeof(EntityPtrVector);
    version_ = 1;
    serLoadFunc_ = &LoadEntityPointerVector;
    serSaveFunc_ = &SaveEntityPointerVector;
  }

  scfa::RRef RVectorType<moho::Entity*>::SubscriptIndex(
    void* obj,
    const int ind
  ) const
  {
    auto* const storage = static_cast<EntityPtrVector*>(obj);
    SCFA_ASSERT(storage != nullptr);
    SCFA_ASSERT(ind >= 0);
    SCFA_ASSERT(storage != nullptr && static_cast<std::size_t>(ind) < GetCount(obj));

    if (!storage || ind < 0 || static_cast<std::size_t>(ind) >= GetCount(obj)) {
      return MakeEntityPointerSlotRef(nullptr);
    }

    return MakeEntityPointerSlotRef(&(*storage)[static_cast<std::size_t>(ind)]);
  }

  size_t RVectorType<moho::Entity*>::GetCount(
    void* obj
  ) const
  {
    if (!obj) {
      return 0u;
    }

    return static_cast<const EntityPtrVector*>(obj)->size();
  }

  void RVectorType<moho::Entity*>::SetCount(
    void* obj,
    const int count
  ) const
  {
    auto* const storage = static_cast<EntityPtrVector*>(obj);
    SCFA_ASSERT(storage != nullptr);
    SCFA_ASSERT(count >= 0);
    if (!storage || count < 0) {
      return;
    }

    storage->resize(static_cast<std::size_t>(count), nullptr);
  }

  RFastVectorType<moho::Entity*>::~RFastVectorType() = default;

  /**
   * Builds `fastvector<Entity *>` once from the `Entity*` pointer type and
   * returns it.
   */
  const char* RFastVectorType<moho::Entity*>::GetName() const
  {
    static const fa::string sName = scfa::STR_Printf("fastvector<%s>", moho::Entity::GetPointerType()->GetName());
    return sName.c_str();
  }

  /**
   * Formats inherited lexical text and appends current fastvector element count.
   */
  fa::string RFastVectorType<moho::Entity*>::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    const fa::string base = scfa::RType::GetLexical(ref);
    return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
  }

  const scfa::RIndexed* RFastVectorType<moho::Entity*>::IsIndexed() const
  {
    return this;
  }

  void RFastVectorType<moho::Entity*>::Init()
  {
    size_ = sizeof(scfa::core::FastVectorInline<moho::Entity*>);
    version_ = 1;
    serLoadFunc_ = &LoadFastVectorEntityPointer;
    serSaveFunc_ = &SaveFastVectorEntityPointer;
  }

  scfa::RRef RFastVectorType<moho::Entity*>::SubscriptIndex(
    void* obj,
    const int ind
  ) const
  {
    if (!obj) {
      return MakeEntityPointerSlotRef(nullptr);
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::Entity*>*>(obj);
    SCFA_ASSERT(ind >= 0);
    SCFA_ASSERT(static_cast<std::size_t>(ind) < GetCount(obj));
    if (vec.Data() == nullptr || ind < 0 || static_cast<std::size_t>(ind) >= GetCount(obj)) {
      return MakeEntityPointerSlotRef(nullptr);
    }

    return MakeEntityPointerSlotRef(vec.Data() + ind);
  }

  size_t RFastVectorType<moho::Entity*>::GetCount(
    void* obj
  ) const
  {
    if (!obj) {
      return 0u;
    }

    const auto& vec = *static_cast<const scfa::fastvector<moho::Entity*>*>(obj);
    return vec.size();
  }

  void RFastVectorType<moho::Entity*>::SetCount(
    void* obj,
    const int count
  ) const
  {
    SCFA_ASSERT(obj != nullptr);
    SCFA_ASSERT(count >= 0);
    if (!obj || count < 0) {
      return;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::Entity*>*>(obj);
    moho::Entity* fill = nullptr;
    ResizeFastVectorEntityPointers(static_cast<unsigned int>(count), &fill, vec);
  }
} // namespace scfa

namespace moho
{
  /**
   * Constructs and preregisters RTTI for `vector<Entity*>`.
   */
  scfa::RType* register_VectorEntityPtr_Type_00()
  {
    EntityPtrVectorType* const type = AcquireEntityPtrVectorType();
    scfa::PreRegisterRType(typeid(fa::vector<Entity*>), type);
    return type;
  }

  /**
   * Registers `vector<Entity*>` reflection.
   */
  void register_VectorEntityPtr_Type()
  {
    (void)register_VectorEntityPtr_Type_00();
  }

  /**
   * Constructs and preregisters RTTI for `fastvector<Entity*>`.
   */
  scfa::RType* register_FastVectorEntityPtrType_00()
  {
    EntityPtrFastVectorType* const type = AcquireEntityPtrFastVectorType();
    scfa::PreRegisterRType(typeid(scfa::fastvector<Entity*>), type);
    return type;
  }

  /**
   * Registers `fastvector<Entity*>` reflection.
   */
  void register_FastVectorEntityPtrType()
  {
    (void)register_FastVectorEntityPtrType_00();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_WeakPtr_Entity_Type_00_d52ccd,
  moho::register_WeakPtr_Entity_Type_00
)
SCFA_PREREGISTER_INIT(
  register_VectorEntityPtr_Type_00_d52ccd,
  moho::register_VectorEntityPtr_Type_00
)
SCFA_PREREGISTER_INIT(
  register_FastVectorEntityPtrType_00_d52ccd,
  moho::register_FastVectorEntityPtrType_00
)
