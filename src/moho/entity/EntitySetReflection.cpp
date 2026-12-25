// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/entity/EntitySetReflection.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/FastVector.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/utils/Global.h"
#include "moho/entity/Entity.h"
#include "moho/entity/EntityFastVectorReflection.h"

namespace
{
  using EntitySet = moho::EntitySetTemplate<moho::Entity>;
  using WeakEntitySet = moho::WeakEntitySetTemplate<moho::Entity>;

  [[nodiscard]] moho::EntitySetBaseTypeInfo& AcquireEntitySetBaseTypeInfo()
  {
    static moho::EntitySetBaseTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] moho::EntitySetTypeInfo& AcquireEntitySetTypeInfo()
  {
    static moho::EntitySetTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] moho::WeakEntitySetTypeInfo& AcquireWeakEntitySetTypeInfo()
  {
    static moho::WeakEntitySetTypeInfo sInstance;
    return sInstance;
  }

  /**
   * Resolves and caches RTTI for one `fastvector<Entity*>` lane.
   */
  [[nodiscard]] scfa::RType* ResolveFastVectorEntityPointerType()
  {
    static scfa::RType* type = nullptr;
    if (!type) {
      type = scfa::LookupRType(typeid(scfa::fastvector<moho::Entity*>));
      if (!type) {
        type = moho::register_FastVectorEntityPtrType_00();
      }
    }

    SCFA_ASSERT(type != nullptr);
    return type;
  }

  // ResolveFastVectorEntityPointerType above is the real, heavily-used resolver
  // and already covers this address's behavior.

  [[nodiscard]] scfa::RRef MakeEntitySetBaseRef(
    moho::EntitySetBase* object
  )
  {
    scfa::RRef ref{};
    ref.mObj = object;
    ref.mType = scfa::CachedLookup<moho::EntitySetBase>(moho::EntitySetBase::sType);
    return ref;
  }

  // `EntitySetBaseSerializer::Deserialize` below already calls
  // `DeserializeEntitySetBaseSerializerBody` above directly.

  // `EntitySetBaseSerializer::Serialize` below already calls
  // `SerializeEntitySetBaseSerializerBody` above directly.

  /**
   * Clears reflected base/field vectors for `EntitySetBaseTypeInfo`.
   */
  void reset_EntitySetBaseTypeInfoVectors(
    moho::EntitySetBaseTypeInfo* const typeInfo
  )
  {
    if (!typeInfo) {
      return;
    }

    typeInfo->fields_ = {};
    typeInfo->bases_ = {};
  }

  /**
   * Clears reflected base/field vectors for `EntitySetTypeInfo`.
   */
  void reset_EntitySetTypeInfoVectors(
    moho::EntitySetTypeInfo* const typeInfo
  )
  {
    if (!typeInfo) {
      return;
    }

    typeInfo->fields_ = {};
    typeInfo->bases_ = {};
  }

  /**
   * Clears reflected base/field vectors for `WeakEntitySetTypeInfo`.
   */
  void reset_WeakEntitySetTypeInfoVectors(
    moho::WeakEntitySetTypeInfo* const typeInfo
  )
  {
    if (!typeInfo) {
      return;
    }

    typeInfo->fields_ = {};
    typeInfo->bases_ = {};
  }

} // namespace

namespace moho
{
  EntitySetBaseTypeInfo::EntitySetBaseTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(EntitySetBase), this);
  }

  EntitySetBaseTypeInfo::~EntitySetBaseTypeInfo()
  {
    reset_EntitySetBaseTypeInfoVectors(this);
  }

  const char* EntitySetBaseTypeInfo::GetName() const
  {
    return "EntitySetBase";
  }

  void EntitySetBaseTypeInfo::Init()
  {
    size_ = sizeof(EntitySetBase);
    scfa::RType::Init();
    Finish();
  }

  EntitySetTypeInfo::EntitySetTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(EntitySet), this);
  }

  EntitySetTypeInfo::~EntitySetTypeInfo()
  {
    reset_EntitySetTypeInfoVectors(this);
  }

  const char* EntitySetTypeInfo::GetName() const
  {
    return "EntitySet";
  }

  void EntitySetTypeInfo::AddBase_EntitySetBaseVariant1(
    scfa::RType* const typeInfo
  )
  {
    scfa::RType* const baseType = scfa::CachedLookup<moho::EntitySetBase>(moho::EntitySetBase::sType);

    SCFA_ASSERT(typeInfo != nullptr);
    SCFA_ASSERT(baseType != nullptr);
    if (!typeInfo || !baseType) {
      return;
    }

    scfa::AddReflectedBaseType(typeInfo, baseType);
  }

  /**
   * Bridge thunk that forwards to `EntitySetTypeInfo::AddBase_EntitySetBase`.
   */
  void add_EntitySetBaseBase(
    scfa::RType* const typeInfo
  )
  {
    EntitySetTypeInfo::AddBase_EntitySetBaseVariant1(typeInfo);
  }

  void EntitySetTypeInfo::Init()
  {
    size_ = sizeof(EntitySet);
    scfa::RType::Init();
    add_EntitySetBaseBase(this);
    Finish();
  }

  WeakEntitySetTypeInfo::WeakEntitySetTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(WeakEntitySet), this);
  }

  WeakEntitySetTypeInfo::~WeakEntitySetTypeInfo()
  {
    reset_WeakEntitySetTypeInfoVectors(this);
  }

  const char* WeakEntitySetTypeInfo::GetName() const
  {
    return "WeakEntitySet";
  }

  void WeakEntitySetTypeInfo::AddBase_EntitySet(
    scfa::RType* const typeInfo
  )
  {
    scfa::RType* const baseType = scfa::CachedLookup<EntitySet>(EntitySet::sType);

    SCFA_ASSERT(typeInfo != nullptr);
    SCFA_ASSERT(baseType != nullptr);
    if (!typeInfo || !baseType) {
      return;
    }

    scfa::AddReflectedBaseType(typeInfo, baseType);
  }

  /**
   * Bridge thunk that forwards to `WeakEntitySetTypeInfo::AddBase_EntitySet`.
   */
  void add_EntitySetBaseWeakBase(
    scfa::RType* const typeInfo
  )
  {
    WeakEntitySetTypeInfo::AddBase_EntitySet(typeInfo);
  }

  void WeakEntitySetTypeInfo::Init()
  {
    size_ = sizeof(WeakEntitySet);
    scfa::RType::Init();
    add_EntitySetBaseWeakBase(this);
    Finish();
  }

  void register_EntitySetBaseTypeInfo()
  {
    (void)AcquireEntitySetBaseTypeInfo();
  }

  void register_EntitySetTypeInfo()
  {
    (void)AcquireEntitySetTypeInfo();
  }

  void register_WeakEntitySetTypeInfo()
  {
    (void)AcquireWeakEntitySetTypeInfo();
  }
} // namespace moho

namespace
{
  struct EntitySetReflectionBootstrap
  {
    EntitySetReflectionBootstrap()
    {
      (void)moho::register_EntitySetBaseTypeInfo();
      (void)moho::register_EntitySetTypeInfo();
      (void)moho::register_WeakEntitySetTypeInfo();
    }
  };

  EntitySetReflectionBootstrap gEntitySetReflectionBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_EntitySetBaseTypeInfo_2618e1,
  moho::register_EntitySetBaseTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_EntitySetTypeInfo_2618e1,
  moho::register_EntitySetTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_WeakEntitySetTypeInfo_2618e1,
  moho::register_WeakEntitySetTypeInfo
)

namespace moho
{
  /**
   * Tracks one `EntitySetBase` pointer lane and deserializes the embedded
   * `fastvector<Entity*>` payload from archive storage.
   */
  void EntitySetBase::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (!archive) {
      return;
    }

    const scfa::RRef selfRef = MakeEntitySetBaseRef(this);
    archive->TrackPointer(selfRef);

    const scfa::RRef owner{};
    archive->Read(ResolveFastVectorEntityPointerType(), &mVec, owner);
  }

  /**
   * Marks one pre-created `EntitySetBase` pointer lane and serializes the
   * embedded `fastvector<Entity*>` payload to archive storage.
   */
  void EntitySetBase::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (!archive) {
      return;
    }

    scfa::RRef selfRef = MakeEntitySetBaseRef(const_cast<moho::EntitySetBase*>(this));
    archive->PreCreatedPtr(selfRef);

    const scfa::RRef owner{};
    archive->Write(ResolveFastVectorEntityPointerType(), &mVec, owner);
  }

  template <class T>
  void EntitySetTemplate<T>::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    archive->Read(scfa::RTypeOf<EntitySetBase>(), static_cast<EntitySetBase*>(this), scfa::RRef{});
  }

  template <class T>
  void EntitySetTemplate<T>::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    archive->Write(scfa::RTypeOf<EntitySetBase>(), static_cast<const EntitySetBase*>(this), scfa::RRef{});
  }

  template <class T>
  void WeakEntitySetTemplate<T>::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    archive->Read(scfa::RTypeOf<EntitySetTemplate<T>>(), static_cast<EntitySetTemplate<T>*>(this), scfa::RRef{});
  }

  template <class T>
  void WeakEntitySetTemplate<T>::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    archive->Write(scfa::RTypeOf<EntitySetTemplate<T>>(), static_cast<const EntitySetTemplate<T>*>(this), scfa::RRef{});
  }

  template void EntitySetTemplate<Entity>::MemberDeserialize(scfa::ReadArchive*);
  template void EntitySetTemplate<Entity>::MemberSerialize(scfa::WriteArchive*) const;
  template void EntitySetTemplate<Unit>::MemberDeserialize(scfa::ReadArchive*);
  template void EntitySetTemplate<Unit>::MemberSerialize(scfa::WriteArchive*) const;
  template void WeakEntitySetTemplate<Entity>::MemberDeserialize(scfa::ReadArchive*);
  template void WeakEntitySetTemplate<Entity>::MemberSerialize(scfa::WriteArchive*) const;
  template void WeakEntitySetTemplate<Unit>::MemberDeserialize(scfa::ReadArchive*);
  template void WeakEntitySetTemplate<Unit>::MemberSerialize(scfa::WriteArchive*) const;
} // namespace moho

namespace moho
{
  struct EntitySetBaseSerializer : scfa::SerSaveLoadHelper<EntitySetBase>
  {};
} // namespace moho

namespace
{
  moho::EntitySetBaseSerializer gEntitySetBaseSerializer;
} // namespace

namespace moho
{
  /**
   * `scfa::SerSaveLoadHelper<EntitySetTemplate<Entity>>`.
   */
  struct EntitySetSerializer : scfa::SerSaveLoadHelper<EntitySetTemplate<Entity>>
  {};
} // namespace moho

namespace
{
  moho::EntitySetSerializer gEntitySetSerializer;
} // namespace

namespace moho
{
  /**
   * `scfa::SerSaveLoadHelper<WeakEntitySetTemplate<Entity>>`.
   */
  struct WeakEntitySetSerializer : scfa::SerSaveLoadHelper<WeakEntitySetTemplate<Entity>>
  {};
} // namespace moho

namespace
{
  moho::WeakEntitySetSerializer gWeakEntitySetSerializer;
} // namespace
