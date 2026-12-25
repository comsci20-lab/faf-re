// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/serialization/PrefetchHandleBaseVectorReflection.h"

#include <typeinfo>
#include <utility>

#include "scfa/core/containers/String.h"
#include "scfa/core/utils/Global.h"

namespace
{
  [[nodiscard]] const scfa::RRef& NullOwnerRef()
  {
    static const scfa::RRef kNullOwner{nullptr, nullptr};
    return kNullOwner;
  }

  /**
   * Reads vector count, deserializes each `PrefetchHandleBase` element, and
   * replaces destination vector storage.
   */
  void LoadPrefetchHandleBaseVector(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef*
  )
  {
    auto* const storage = static_cast<fa::vector<moho::PrefetchHandleBase>*>(objectPtr);
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(storage != nullptr);
    if (!archive || !storage) {
      return;
    }

    unsigned int count = 0;
    archive->ReadCount(&count);

    fa::vector<moho::PrefetchHandleBase> loaded{};
    loaded.resize(static_cast<std::size_t>(count));

    scfa::RType* const elementType = moho::PrefetchHandleBase::StaticGetClass();
    for (unsigned int i = 0; i < count; ++i) {
      archive->Read(elementType, &loaded[static_cast<std::size_t>(i)], NullOwnerRef());
    }

    *storage = std::move(loaded);
  }

  /**
   * Writes vector count and serializes each `PrefetchHandleBase` element.
   */
  void SavePrefetchHandleBaseVector(
    scfa::WriteArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const storage = static_cast<fa::vector<moho::PrefetchHandleBase>*>(objectPtr);
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(storage != nullptr);
    if (!archive || !storage) {
      return;
    }

    const unsigned int count = static_cast<unsigned int>(storage->size());
    archive->WriteUInt(count);

    scfa::RType* const elementType = moho::PrefetchHandleBase::StaticGetClass();
    const scfa::RRef owner = ownerRef ? *ownerRef : NullOwnerRef();
    for (unsigned int i = 0; i < count; ++i) {
      archive->Write(elementType, &(*storage)[static_cast<std::size_t>(i)], owner);
    }
  }

  scfa::RVectorType<moho::PrefetchHandleBase> gPrefetchHandleBaseVectorType;

  struct PrefetchHandleBaseVectorRegistration
  {
    /**
     * Constructs the global `RVectorType<PrefetchHandleBase>` reflection type
     * instance and pre-registers it for `fa::vector<PrefetchHandleBase>`.
     */
    PrefetchHandleBaseVectorRegistration()
    {
      scfa::PreRegisterRType(typeid(fa::vector<moho::PrefetchHandleBase>), &gPrefetchHandleBaseVectorType);
    }
  };

  PrefetchHandleBaseVectorRegistration gPrefetchHandleBaseVectorRegistration;
} // namespace

scfa::RType* scfa::ResolvePrefetchHandleBaseVectorType()
{
  return scfa::LookupRType(typeid(fa::vector<moho::PrefetchHandleBase>));
}

scfa::RRef* scfa::RRef_PrefetchHandleBase(
  scfa::RRef* outRef,
  moho::PrefetchHandleBase* value
)
{
  if (!outRef) {
    return nullptr;
  }
  outRef->mObj = value;
  outRef->mType = moho::PrefetchHandleBase::StaticGetClass();
  return outRef;
}

scfa::RVectorType<moho::PrefetchHandleBase>::~RVectorType() = default;

const char* scfa::RVectorType<moho::PrefetchHandleBase>::GetName() const
{
  static const fa::string sName = scfa::STR_Printf("vector<%s>", moho::PrefetchHandleBase::StaticGetClass()->GetName());
  return sName.c_str();
}

fa::string scfa::RVectorType<moho::PrefetchHandleBase>::GetLexical(
  const scfa::RRef& ref
) const
{
  const fa::string base = scfa::RType::GetLexical(ref);
  return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
}

const scfa::RIndexed* scfa::RVectorType<moho::PrefetchHandleBase>::IsIndexed() const
{
  return this;
}

void scfa::RVectorType<moho::PrefetchHandleBase>::Init()
{
  size_ = sizeof(fa::vector<moho::PrefetchHandleBase>);
  version_ = 1;
  serLoadFunc_ = &LoadPrefetchHandleBaseVector;
  serSaveFunc_ = &SavePrefetchHandleBaseVector;
}

scfa::RRef scfa::RVectorType<moho::PrefetchHandleBase>::SubscriptIndex(
  void* obj,
  const int ind
) const
{
  auto* const storage = static_cast<fa::vector<moho::PrefetchHandleBase>*>(obj);
  SCFA_ASSERT(storage != nullptr);
  SCFA_ASSERT(ind >= 0);
  SCFA_ASSERT(static_cast<std::size_t>(ind) < GetCount(obj));

  scfa::RRef out{};
  scfa::RRef_PrefetchHandleBase(&out, nullptr);
  if (!storage || ind < 0 || static_cast<std::size_t>(ind) >= GetCount(obj)) {
    return out;
  }

  scfa::RRef_PrefetchHandleBase(&out, &(*storage)[static_cast<std::size_t>(ind)]);
  return out;
}

size_t scfa::RVectorType<moho::PrefetchHandleBase>::GetCount(
  void* obj
) const
{
  if (!obj) {
    return 0u;
  }

  return static_cast<const fa::vector<moho::PrefetchHandleBase>*>(obj)->size();
}

void scfa::RVectorType<moho::PrefetchHandleBase>::SetCount(
  void* obj,
  const int count
) const
{
  auto* const storage = static_cast<fa::vector<moho::PrefetchHandleBase>*>(obj);
  SCFA_ASSERT(storage != nullptr);
  SCFA_ASSERT(count >= 0);
  if (!storage || count < 0) {
    return;
  }

  const moho::PrefetchHandleBase zeroFill{};
  storage->resize(static_cast<std::size_t>(count), zeroFill);
}
